#include "TuiApp.h"
#include "TuiTheme.h"

#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

#include <algorithm>

using namespace ftxui;

namespace fm::tui {

TuiApp::TuiApp(TuiSession& session, QtBridge& bridge)
    : session_(session), bridge_(bridge) {}

void TuiApp::run() {
    // Fullscreen() activa el Alternate Screen Buffer:
    // oculta el contenido previo de la terminal y lo restaura intacto al cerrar.
    auto screen = ScreenInteractive::Fullscreen();

    // Repintado de latencia 0 cuando FrontCore actualiza la sesión desde otro hilo
    session_.setOnChange([&screen]() {
        screen.PostEvent(Event::Custom);
    });

    std::string input_text;
    float scroll_y = 1.0f; // 1.0f = pegado abajo (auto-scroll)

    InputOption input_opt;
    input_opt.multiline = false;
    input_opt.on_enter = [&]() {
        if (input_text.empty()) return;

        std::string submitted = input_text;
        input_text.clear();

        bool should_exit = false;
        if (session_.handleSlashCommand(submitted, should_exit)) {
            if (should_exit) {
                screen.Exit();
            }
            scroll_y = 1.0f;
            return;
        }

        if (session_.isGenerating()) return;

        session_.addMessage(MessageRole::User, "you", submitted);
        scroll_y = 1.0f;
        bridge_.submitPrompt(submitted);
    };

    auto input_box = Input(&input_text, "Escribe un prompt o /help...", input_opt);

    auto main_renderer = Renderer(input_box, [&]() {
        auto stats = session_.snapshotStats();
        auto msgs = session_.snapshotMessages();
        bool busy = session_.isGenerating();

        // 1. Cabecera superior
        auto header = hbox({
            text(" ◆ FronterMind Harness ") | bold | color(theme::Accent),
            text("v0.3.0 ") | color(theme::Muted),
            filler(),
            text(" model: ") | color(theme::Muted),
            text(stats.active_model) | bold | color(theme::User),
            text("  |  dir: ") | color(theme::Muted),
            text(stats.workspace) | color(theme::Muted),
            text(" "),
        });

        // 2. Flujo de conversación y trazas de herramientas
        Elements chat_elements;
        for (const auto& m : msgs) {
            Color tag_color = theme::Muted;
            std::string prefix = "● ";

            switch (m.role) {
                case MessageRole::User:
                    tag_color = theme::User;
                    prefix = "❯ ";
                    break;
                case MessageRole::Assistant:
                    tag_color = theme::Assistant;
                    prefix = "◆ ";
                    break;
                case MessageRole::Tool:
                    tag_color = theme::Tool;
                    prefix = "⚙ ";
                    break;
                case MessageRole::System:
                    tag_color = m.is_error ? theme::Error : theme::Muted;
                    prefix = "• ";
                    break;
            }

            auto entry_box = vbox({
                hbox({
                    text(prefix + m.author) | bold | color(tag_color),
                }),
                hbox({
                    text("  "),
                    paragraph(m.content) | flex,
                }),
                separatorEmpty(),
            });

            chat_elements.push_back(std::move(entry_box));
        }

        auto chat_view = vbox(std::move(chat_elements))
            | focusPositionRelative(0.0f, scroll_y)
            | yframe
            | flex;

        // 3. Caja de entrada
        auto prompt_bar = hbox({
            text(busy ? " ⏳ " : " ❯ ") | bold | color(busy ? theme::Tool : theme::Accent),
            input_box->Render() | flex,
        }) | borderRounded | color(busy ? theme::Tool : theme::Accent);

        // 4. Barra de estado inferior
        auto status_bar = hbox({
            text(busy ? " ● Generando... (Esc para detener)" : " ● Listo")
                | color(busy ? theme::Tool : theme::Assistant),
            filler(),
            text("msgs: " + std::to_string(stats.user_messages + stats.assistant_messages) +
                 "  tools: " + std::to_string(stats.tool_calls) +
                 "  |  /help  PgUp/PgDn  Ctrl+C salir ")
                | color(theme::Muted),
        });

        return vbox({
            header,
            separator() | color(theme::Surface),
            chat_view,
            prompt_bar,
            status_bar,
        });
    });

    // Atajos globales (Scroll, Esc para detener, Ctrl+C para salir)
    auto root = CatchEvent(main_renderer, [&](Event event) {
        if (event == Event::PageUp) {
            scroll_y = std::max(0.0f, scroll_y - 0.15f);
            return true;
        }
        if (event == Event::PageDown) {
            scroll_y = std::min(1.0f, scroll_y + 0.15f);
            return true;
        }
        if (event == Event::Escape && session_.isGenerating()) {
            bridge_.abortGeneration();
            return true;
        }
        if (event == Event::CtrlC) {
            screen.Exit();
            return true;
        }
        return false;
    });

    screen.Loop(root);
    session_.setOnChange(nullptr);
}

} // namespace fm::tui
