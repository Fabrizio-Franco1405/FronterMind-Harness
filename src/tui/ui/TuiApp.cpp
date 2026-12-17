#include "TuiApp.h"
#include "ChatView.h"
#include "MarkdownRenderer.h"
#include "Sidebar.h"
#include "TuiTheme.h"

#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

using namespace ftxui;

namespace {

void parseManagedCommand(const std::string& full_cmd,
                         std::string& out_binary,
                         std::string& out_args,
                         std::string& out_endpoint) {
    std::istringstream iss(full_cmd);
    iss >> out_binary;

    std::string rest;
    std::getline(iss, rest);
    auto first_non_space = rest.find_first_not_of(" \t");
    out_args = (first_non_space == std::string::npos) ? "" : rest.substr(first_non_space);

    std::string port = "8080";
    std::istringstream arg_stream(out_args);
    std::string tok;
    while (arg_stream >> tok) {
        if ((tok == "--port" || tok == "-p") && (arg_stream >> tok)) {
            port = tok;
            break;
        }
    }
    out_endpoint = "http://127.0.0.1:" + port + "/v1/chat/completions";
}

struct SlashCmdInfo {
    std::string cmd;
    std::string desc;
};

const std::vector<SlashCmdInfo> kSlashCommands = {
    {"/start",   "Enciende el motor local del perfil activo (Ctrl+E)"},
    {"/stop",    "Apaga el motor local en ejecución (Ctrl+E)"},
    {"/models",  "Abre el gestor de modelos guardados y BYOK (Ctrl+K)"},
    {"/clear",   "Limpia el historial de pantalla y la memoria"},
    {"/status",  "Muestra endpoint, modelo, tokens y tiempo activo"},
    {"/help",    "Abre la tabla completa de comandos y atajos (F1)"},
    {"/exit",    "Cierra la TUI, apaga el motor y muestra el resumen"},
    {"/ctx",     "Cambia el límite de contexto (ej. /ctx 16384)"},
};

} // namespace

namespace fm::tui {

TuiApp::TuiApp(TuiSession& session, IBackend& backend, ModelStore& store)
    : session_(session), backend_(backend), store_(store) {}

void TuiApp::run() {
    auto screen = ScreenInteractive::Fullscreen();

    session_.setOnChange([&screen]() {
        screen.PostEvent(Event::Custom);
    });

    // Hilo ligero para animar el spinner solo mientras genera
    std::atomic<bool> anim_alive{true};
    std::atomic<size_t> spinner_frame{0};
    std::thread anim_thread([&]() {
        while (anim_alive.load()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            if (session_.isGenerating()) {
                spinner_frame.fetch_add(1);
                screen.PostEvent(Event::Custom);
            }
        }
    });

    // 0 = Chat principal, 1 = Modal Modelos, 2 = Modal Ayuda
    int active_modal = 0;
    int modal_tab_idx = 0; // 0 = Mis Modelos, 1 = + Agregar Modelo
    bool show_sidebar = true;
    float scroll_y = 1.0f;

    std::string input_text;
    std::string active_profile_name = "Sin configurar";
    std::string active_profile_type;
    bool has_api_key = false;

    std::vector<std::string> saved_labels;
    int selected_model_idx = 0;

    auto syncStoreState = [&]() {
        saved_labels.clear();
        for (const auto& m : store_.models()) {
            std::string tag = (m.type == "managed") ? " [Gestionado]"
                            : (m.type == "api" || !m.api_key.empty()) ? " [API]"
                            : " [Local URL]";
            saved_labels.push_back(m.name + tag);
        }
        if (const auto* active = store_.activeModel()) {
            active_profile_name = active->name;
            active_profile_type = active->type;
            has_api_key = !active->api_key.empty();
            selected_model_idx = store_.activeIndex();
        } else {
            active_profile_name = "Sin configurar";
            active_profile_type.clear();
            has_api_key = false;
            selected_model_idx = 0;
        }
    };
    syncStoreState();

    // Estado del formulario "+ Agregar Modelo"
    std::vector<std::string> engine_types = {
        "Local Gestionado (comando)",
        "Local Externo (URL)",
        "API (BYOK)"
    };
    int new_type_idx = 0;
    std::string new_name;
    std::string new_command;
    std::string new_endpoint;
    std::string new_model_id;
    std::string new_api_key;
    std::string modal_feedback;

    auto clearForm = [&]() {
        new_type_idx = 0;
        new_name.clear();
        new_command.clear();
        new_endpoint.clear();
        new_model_id.clear();
        new_api_key.clear();
        modal_feedback.clear();
    };

    auto applyActiveProfile = [&]() {
        if (const auto* active = store_.activeModel()) {
            session_.setActiveModel(active->model_id);
            session_.setServerUrl(active->endpoint);
            backend_.setServerUrl(active->endpoint);
            backend_.setApiKey(active->api_key);
        } else {
            session_.setActiveModel("Sin configurar");
            session_.setServerUrl("");
            backend_.setServerUrl("");
            backend_.setApiKey("");
        }
        syncStoreState();
    };

    auto toggleEngine = [&]() {
        const auto* active = store_.activeModel();
        if (!active || active->type != "managed" || active->binary_path.empty()) {
            session_.addMessage(
                MessageRole::System,
                "Error",
                "El perfil activo no es un motor local gestionado. Crea uno en Ctrl+K -> Local Gestionado.",
                true
            );
            return;
        }
        if (session_.snapshotStats().engine_running) {
            backend_.stopEngine();
        } else {
            backend_.startEngine(active->binary_path, active->launch_args);
        }
    };

    auto chatInputTransform = [](InputState state) {
        if (state.is_placeholder) {
            return state.element | color(theme::Muted) | dim;
        }
        return state.element | color(Color::White);
    };

    auto modalInputTransform = [](InputState state) {
        if (state.is_placeholder) {
            state.element = state.element | color(theme::Muted) | dim;
        } else {
            state.element = state.element | color(Color::White);
        }
        if (state.focused) {
            state.element = state.element | bgcolor(theme::Surface);
        }
        return state.element;
    };

    Component name_input;

    auto openModelsModal = [&]() {
        clearForm();
        syncStoreState();
        modal_tab_idx = store_.models().empty() ? 1 : 0;
        active_modal = 1;
        if (modal_tab_idx == 1 && name_input) {
            name_input->TakeFocus();
        }
    };

    // --- 1. Input principal del chat ---
    InputOption chat_input_opt;
    chat_input_opt.multiline = false;
    chat_input_opt.transform = chatInputTransform;
    chat_input_opt.on_enter = [&]() {
        if (input_text.empty()) return;

        std::string submitted = input_text;
        input_text.clear();

        if (submitted == "/connect" || submitted == "/models" || submitted == "/model") {
            openModelsModal();
            return;
        }
        if (submitted == "/help") {
            active_modal = 2;
            return;
        }

        auto cmd = session_.handleSlashCommand(submitted);
        if (cmd.handled) {
            if (cmd.start_engine) {
                if (!session_.snapshotStats().engine_running) toggleEngine();
            }
            if (cmd.stop_engine) {
                backend_.stopEngine();
            }
            if (cmd.clear_backend_memory) backend_.clearMemory();
            if (!cmd.new_server_url.empty()) backend_.setServerUrl(cmd.new_server_url);
            if (cmd.should_exit) screen.Exit();
            scroll_y = 1.0f;
            return;
        }

        if (session_.isGenerating()) return;

        if (session_.snapshotStats().server_url.empty()) {
            session_.addMessage(
                MessageRole::System,
                "Error",
                "No hay ningún modelo configurado. Pulsa Ctrl+K o escribe /models para agregar uno.",
                true
            );
            scroll_y = 1.0f;
            return;
        }

        auto model = session_.snapshotStats().active_model;
        session_.addMessage(MessageRole::User, "You", submitted);
        scroll_y = 1.0f;
        backend_.submitPrompt(model, submitted);
    };
    auto chat_input = Input(&input_text, "Escribe tu prompt o / para ver comandos...", chat_input_opt);

    // --- 2. Pestañas del Modal de Modelos ---
    std::vector<std::string> modal_tab_names = {" Mis Modelos ", " + Agregar Modelo "};
    auto modal_tab_toggle = Toggle(&modal_tab_names, &modal_tab_idx);

    auto saved_radio = Radiobox(&saved_labels, &selected_model_idx);

    auto use_selected_btn = Button(" Usar seleccionado ", [&]() {
        if (saved_labels.empty()) return;
        store_.setActiveIndex(selected_model_idx);
        applyActiveProfile();
        if (const auto* m = store_.activeModel()) {
            session_.addMessage(MessageRole::System, "Provider", "Modelo activo: " + m->name + " -> " + m->endpoint);
        }
        active_modal = 0;
    }, ButtonOption::Animated(theme::User));

    auto delete_selected_btn = Button(" Eliminar ", [&]() {
        if (saved_labels.empty()) return;
        store_.removeModel(selected_model_idx);
        applyActiveProfile();
        if (store_.models().empty()) {
            modal_tab_idx = 1;
        }
    }, ButtonOption::Animated(theme::Error));

    auto close_saved_btn = Button(" Cerrar (Esc) ", [&]() {
        active_modal = 0;
    }, ButtonOption::Animated(theme::Surface));

    auto saved_tab_container = Container::Vertical({
        saved_radio,
        Container::Horizontal({use_selected_btn, delete_selected_btn, close_saved_btn}),
    });

    auto type_toggle = Toggle(&engine_types, &new_type_idx);

    InputOption name_opt; name_opt.multiline = false; name_opt.transform = modalInputTransform;
    name_input = Input(&new_name, "ej. Qwen3 8B / DeepSeek Chat", name_opt);

    InputOption cmd_opt; cmd_opt.multiline = false; cmd_opt.transform = modalInputTransform;
    auto cmd_input = Input(&new_command, "ej. llama-server -hf Qwen/Qwen3-8B-GGUF:Q4_K_M --port 9931", cmd_opt);

    InputOption url_opt; url_opt.multiline = false; url_opt.transform = modalInputTransform;
    auto url_input = Input(&new_endpoint, "ej. https://openrouter.ai/api/v1/chat/completions", url_opt);

    InputOption model_opt; model_opt.multiline = false; model_opt.transform = modalInputTransform;
    auto model_input = Input(&new_model_id, "ej. deepseek/deepseek-chat", model_opt);

    InputOption key_opt; key_opt.multiline = false; key_opt.password = true; key_opt.transform = modalInputTransform;
    auto key_input = Input(&new_api_key, "sk-...", key_opt);

    auto cmd_maybe   = Maybe(cmd_input,   [&]() { return new_type_idx == 0; });
    auto url_maybe   = Maybe(url_input,   [&]() { return new_type_idx != 0; });
    auto model_maybe = Maybe(model_input, [&]() { return new_type_idx != 0; });
    auto key_maybe   = Maybe(key_input,   [&]() { return new_type_idx == 2; });

    auto add_btn = Button(" Guardar y Usar ", [&]() {
        if (new_name.empty()) {
            modal_feedback = "Escribe un Nombre para identificar el perfil.";
            return;
        }

        ModelProfile profile;
        profile.name = new_name;

        if (new_type_idx == 0) {
            if (new_command.empty()) {
                modal_feedback = "Pega el comando completo de llama-server.";
                return;
            }
            profile.type = "managed";
            profile.model_id = "local";
            parseManagedCommand(new_command, profile.binary_path, profile.launch_args, profile.endpoint);
        } else if (new_type_idx == 1) {
            if (new_endpoint.empty()) {
                modal_feedback = "Ingresa la URL del endpoint local.";
                return;
            }
            profile.type = "local";
            profile.endpoint = new_endpoint;
            profile.model_id = new_model_id.empty() ? "local" : new_model_id;
        } else {
            if (new_endpoint.empty() || new_model_id.empty() || new_api_key.empty()) {
                modal_feedback = "Completa Endpoint, Model ID y API Key.";
                return;
            }
            profile.type = "api";
            profile.endpoint = new_endpoint;
            profile.model_id = new_model_id;
            profile.api_key = new_api_key;
        }

        store_.addModel(std::move(profile), true);
        applyActiveProfile();

        if (const auto* m = store_.activeModel()) {
            std::string hint = (m->type == "managed")
                ? " | Pulsa Ctrl+E o escribe /start para encender el motor."
                : "";
            session_.addMessage(MessageRole::System, "Provider",
                "Modelo guardado: " + m->name + " (" + m->endpoint + ")" + hint);
        }
        clearForm();
        active_modal = 0;
    }, ButtonOption::Animated(theme::Accent));

    auto cancel_add_btn = Button(" Cancelar (Esc) ", [&]() {
        clearForm();
        active_modal = 0;
    }, ButtonOption::Animated(theme::Surface));

    auto add_tab_container = Container::Vertical({
        type_toggle,
        name_input,
        cmd_maybe,
        url_maybe,
        model_maybe,
        key_maybe,
        Container::Horizontal({add_btn, cancel_add_btn}),
    });

    auto modal_body_tab = Container::Tab({
        saved_tab_container,
        add_tab_container,
    }, &modal_tab_idx);

    auto models_modal_container = Container::Vertical({
        modal_tab_toggle,
        modal_body_tab,
    });

    // --- 3. Modal de Ayuda ---
    auto close_help_btn = Button(" Cerrar (Esc) ", [&]() {
        active_modal = 0;
    }, ButtonOption::Animated(theme::Accent));

    auto tab_container = Container::Tab({
        chat_input,
        models_modal_container,
        close_help_btn,
    }, &active_modal);

    // --- Renderizador Principal ---
    auto main_renderer = Renderer(tab_container, [&]() {
        auto stats = session_.snapshotStats();
        auto msgs = session_.snapshotMessages();
        bool busy = session_.isGenerating();
        size_t frame = spinner_frame.load();

        std::string badge = has_api_key ? " [API] "
                          : (active_profile_type == "managed")
                              ? (stats.engine_running ? " [MOTOR ON] " : " [MOTOR OFF] ")
                              : (stats.server_url.empty() ? " [OFFLINE] " : " [LOCAL] ");

        Color badge_color = (has_api_key || stats.engine_running) ? theme::Assistant : theme::Muted;

        auto header = hbox({
            text(" ◆ FRONTERMIND ") | bold | color(Color::Black) | bgcolor(theme::Accent),
            text(" v0.3.0 ") | color(theme::Muted),
            filler(),
            text(" " + active_profile_name + " ") | color(theme::Tool) | bold,
            text("•") | color(theme::Muted),
            text(" " + stats.active_model + " ") | color(theme::User) | bold,
            text(badge) | bold | color(badge_color),
        });

        Element center_area = ChatView::render(msgs, stats, busy, frame, scroll_y);
        Element sidebar = Sidebar::render(stats, active_profile_name, store_.models().size());

        // Menú flotante de comandos al escribir "/"
        Element slash_popup = emptyElement();
        if (active_modal == 0 && !input_text.empty() && input_text[0] == '/') {
            Elements rows;
            for (const auto& c : kSlashCommands) {
                if (c.cmd.rfind(input_text, 0) == 0) {
                    rows.push_back(hbox({
                        text(" " + c.cmd) | bold | color(theme::Accent) | size(WIDTH, EQUAL, 12),
                        text(c.desc) | color(Color::White),
                    }));
                }
            }
            if (!rows.empty()) {
                slash_popup = vbox({
                    text(" Comandos disponibles:") | color(theme::Muted),
                    vbox(std::move(rows)),
                }) | borderRounded | color(theme::Accent);
            }
        }

        auto prompt_bar = hbox({
            text(" ❯ ") | bold | color(busy ? theme::Muted : theme::Accent),
            chat_input->Render() | flex,
        }) | borderRounded | color(busy ? theme::Surface : theme::Accent);

        auto status_bar = hbox({
            text(busy ? (" " + MarkdownRenderer::spinnerChar(frame) + " Generando... (Esc detener)") : " ● Listo")
                | color(busy ? theme::Tool : theme::Assistant),
            filler(),
            text(" [Ctrl+E] Motor ON/OFF  |  [Ctrl+K] Modelos  |  [F1] Ayuda  |  [Ctrl+C] Salir ")
                | color(theme::Muted),
        });

        Element body = show_sidebar
            ? hbox({center_area | flex, text(" "), sidebar})
            : center_area | flex;

        Element base_ui = vbox({
            header,
            separator() | color(theme::Surface),
            body | flex,
            slash_popup,
            prompt_bar,
            status_bar,
        });

        // --- Overlay Modal 1: Gestor de Modelos ---
        if (active_modal == 1) {
            Element tab_content;
            if (modal_tab_idx == 0) {
                tab_content = saved_labels.empty()
                    ? vbox({
                        separatorEmpty(),
                        text("No hay modelos guardados todavía.") | color(theme::Muted) | center,
                        text("Cambia a la pestaña '+ Agregar Modelo' (→) para crear uno.") | color(theme::User) | center,
                        separatorEmpty(),
                        hbox({filler(), close_saved_btn->Render(), filler()}),
                    })
                    : vbox({
                        text("Archivo: " + store_.configFilePath()) | color(theme::Muted) | dim,
                        separatorEmpty(),
                        saved_radio->Render(),
                        separatorEmpty(),
                        hbox({filler(), use_selected_btn->Render(), text(" "), delete_selected_btn->Render(), text(" "), close_saved_btn->Render(), filler()}),
                    });
            } else {
                Elements form_rows = {
                    hbox({text(" Tipo:     ") | color(theme::Tool) | size(WIDTH, EQUAL, 12), type_toggle->Render()}),
                    separatorEmpty(),
                    hbox({text(" Nombre:   ") | color(theme::User) | size(WIDTH, EQUAL, 12), name_input->Render() | flex}),
                };
                if (new_type_idx == 0) {
                    form_rows.push_back(hbox({text(" Comando:  ") | color(theme::User) | size(WIDTH, EQUAL, 12), cmd_input->Render() | flex}));
                    form_rows.push_back(text("           (El puerto y el ID se detectan automáticamente)") | color(theme::Muted) | dim);
                } else {
                    form_rows.push_back(hbox({text(" Endpoint: ") | color(theme::User) | size(WIDTH, EQUAL, 12), url_input->Render() | flex}));
                    form_rows.push_back(hbox({text(" Model ID: ") | color(theme::User) | size(WIDTH, EQUAL, 12), model_input->Render() | flex}));
                    if (new_type_idx == 2) {
                        form_rows.push_back(hbox({text(" API Key:  ") | color(theme::Tool) | size(WIDTH, EQUAL, 12), key_input->Render() | flex}));
                    }
                }
                if (!modal_feedback.empty()) {
                    form_rows.push_back(separatorEmpty());
                    form_rows.push_back(text(" " + modal_feedback) | color(theme::Error));
                }
                form_rows.push_back(separatorEmpty());
                form_rows.push_back(hbox({filler(), add_btn->Render(), text("  "), cancel_add_btn->Render(), filler()}));
                tab_content = vbox(std::move(form_rows));
            }

            auto modal = vbox({
                text(" ◆ GESTOR DE MODELOS (LOCAL / BYOK) ") | bold | color(theme::Accent) | center,
                separator() | color(theme::Surface),
                hbox({filler(), modal_tab_toggle->Render(), filler()}),
                separator() | color(theme::Surface),
                tab_content,
                separatorEmpty(),
                text(" Usa Tab / ↑↓ para moverte • ←→ en Tipo • Enter en botones • Esc para cerrar ") | color(theme::Muted) | dim | center,
            }) | size(WIDTH, EQUAL, 82)
               | borderDouble
               | color(theme::Accent)
               | bgcolor(Color::RGB(24, 24, 37));

            return dbox({base_ui | dim, modal | clear_under | center});
        }

        // --- Overlay Modal 2: Ayuda ---
        if (active_modal == 2) {
            Elements cmd_col, desc_col;
            for (const auto& c : kSlashCommands) {
                cmd_col.push_back(text(" " + c.cmd + " ") | bold | color(theme::Accent));
                desc_col.push_back(text(c.desc) | color(Color::White));
            }

            auto help_modal = vbox({
                text(" ◆ COMANDOS Y ATAJOS DE FRONTERMIND ") | bold | color(theme::Accent) | center,
                separator() | color(theme::Surface),
                hbox({
                    vbox(std::move(cmd_col)) | size(WIDTH, EQUAL, 14),
                    vbox(std::move(desc_col)) | flex,
                }),
                separator() | color(theme::Surface),
                hbox({filler(), close_help_btn->Render(), filler()}),
            }) | size(WIDTH, EQUAL, 74) | borderDouble | color(theme::User) | bgcolor(Color::RGB(24, 24, 37));

            return dbox({base_ui | dim, help_modal | clear_under | center});
        }

        return base_ui;
    });

    auto root = CatchEvent(main_renderer, [&](Event event) {
        if (event == Event::Special("\x03")) { // Ctrl+C
            screen.Exit();
            return true;
        }
        if (event == Event::Special("\x0b")) { // Ctrl+K
            if (active_modal == 1) {
                clearForm();
                active_modal = 0;
            } else {
                openModelsModal();
            }
            return true;
        }
        if (event == Event::Special("\x05")) { // Ctrl+E
            toggleEngine();
            return true;
        }
        if (event == Event::Special("\x02")) { // Ctrl+B
            show_sidebar = !show_sidebar;
            return true;
        }
        if (event == Event::F1) {
            active_modal = (active_modal == 2) ? 0 : 2;
            return true;
        }
        if (event == Event::Escape) {
            if (active_modal != 0) {
                clearForm();
                active_modal = 0;
                return true;
            }
            if (session_.isGenerating()) {
                backend_.abortGeneration();
                return true;
            }
        }
        if (active_modal == 0) {
            if (event == Event::PageUp) {
                scroll_y = std::max(0.0f, scroll_y - 0.15f);
                return true;
            }
            if (event == Event::PageDown) {
                scroll_y = std::min(1.0f, scroll_y + 0.15f);
                return true;
            }
            if (event.is_mouse()) {
                if (event.mouse().button == Mouse::WheelUp) {
                    scroll_y = std::max(0.0f, scroll_y - 0.08f);
                    return true;
                }
                if (event.mouse().button == Mouse::WheelDown) {
                    scroll_y = std::min(1.0f, scroll_y + 0.08f);
                    return true;
                }
            }
        }
        return false;
    });

    screen.Loop(root);

    anim_alive = false;
    if (anim_thread.joinable()) {
        anim_thread.join();
    }
    session_.setOnChange(nullptr);
}

} // namespace fm::tui
