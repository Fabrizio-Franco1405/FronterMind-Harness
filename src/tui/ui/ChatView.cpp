#include "ChatView.h"
#include "MarkdownRenderer.h"
#include "TuiTheme.h"

using namespace ftxui;

namespace fm::tui {

Element ChatView::render(const std::vector<ChatEntry>& msgs,
                         const SessionStats& stats,
                         bool is_generating,
                         size_t spinner_frame,
                         float scroll_y) {
    if (stats.user_messages == 0 && msgs.size() <= 1) {
        return vbox({
            filler(),
            vbox({
                text("  _____ ____   ___  _   _ _____ _____ ____  __  __ ___ _   _ ____  ") | color(theme::Accent) | bold,
                text(" |  ___|  _ \\ / _ \\| \\ | |_   _| ____|  _ \\|  \\/  |_ _| \\ | |  _ \\ ") | color(theme::Accent) | bold,
                text(" | |_  | |_) | | | |  \\| | | | |  _| | |_) | |\\/| || ||  \\| | | | |") | color(theme::User),
                text(" |  _| |  _ <| |_| | |\\  | | | | |___|  _ <| |  | || || |\\  | |_| |") | color(theme::User),
                text(" |_|   |_| \\_\\\\___/|_| \\_| |_| |_____|_| \\_\\_|  |_|___|_| \\_|____/ ") | color(theme::Assistant),
                separatorEmpty(),
                text("Native C++23 Agentic Harness • Zero Latency • Local & BYOK") | color(theme::Muted) | center,
                separatorEmpty(),
                hbox({
                    vbox({
                        text("  Ctrl+K  ") | bold | color(theme::Accent),
                        text("  Ctrl+E  ") | bold | color(theme::Tool),
                        text("  F1      ") | bold | color(theme::User),
                        text("  Ctrl+B  ") | bold | color(theme::Assistant),
                        text("  Ctrl+C  ") | bold | color(theme::Error),
                    }),
                    vbox({
                        text("Ver modelos guardados o agregar uno nuevo") | color(Color::White),
                        text("Encender o apagar motor local gestionado") | color(Color::White),
                        text("Abrir tabla de comandos y atajos") | color(Color::White),
                        text("Mostrar u ocultar panel lateral de estado") | color(Color::White),
                        text("Cerrar sesión y ver resumen") | color(Color::White),
                    }),
                }) | borderRounded | color(theme::Surface) | center,
            }) | center,
            filler(),
        }) | flex;
    }

    Elements chat_elements;
    for (size_t i = 0; i < msgs.size(); ++i) {
        const auto& m = msgs[i];
        bool is_last = (i + 1 == msgs.size());

        Color tag_color = theme::Muted;
        std::string prefix = "• ";

        switch (m.role) {
            case MessageRole::User:      tag_color = theme::User;      prefix = "❯ "; break;
            case MessageRole::Assistant: tag_color = theme::Assistant; prefix = "◆ "; break;
            case MessageRole::Tool:      tag_color = m.is_error ? theme::Error : theme::Tool; prefix = "⚙ "; break;
            case MessageRole::System:    tag_color = m.is_error ? theme::Error : theme::Muted; prefix = "• "; break;
        }

        Element body_el = (m.role == MessageRole::Assistant)
            ? MarkdownRenderer::render(m.content, is_generating && is_last, spinner_frame, Color::White)
            : MarkdownRenderer::render(m.content, false, 0, m.is_error ? theme::Error : Color::White);

        chat_elements.push_back(vbox({
            hbox({text(prefix + m.author) | bold | color(tag_color)}),
            hbox({text("  "), body_el | flex}),
            separatorEmpty(),
        }));
    }

    // Indicador animado si el agente está esperando el primer token o ejecutando una tool
    if (is_generating && (msgs.empty() || msgs.back().role != MessageRole::Assistant)) {
        chat_elements.push_back(hbox({
            text(" " + MarkdownRenderer::spinnerChar(spinner_frame) + " Procesando solicitud...")
                | bold | color(theme::Accent),
        }));
    }

    return vbox(std::move(chat_elements))
        | focusPositionRelative(0.0f, scroll_y)
        | vscroll_indicator
        | yframe
        | flex;
}

} // namespace fm::tui
