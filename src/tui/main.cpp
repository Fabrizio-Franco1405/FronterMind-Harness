#include "ModelStore.h"
#include "QtBridge.h"
#include "TuiApp.h"
#include "TuiSession.h"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>

namespace {

std::string formatDuration(std::chrono::seconds total_secs) {
    auto hours = std::chrono::duration_cast<std::chrono::hours>(total_secs);
    total_secs -= hours;
    auto mins = std::chrono::duration_cast<std::chrono::minutes>(total_secs);
    total_secs -= mins;

    std::ostringstream oss;
    if (hours.count() > 0) {
        oss << hours.count() << "h " << mins.count() << "m " << total_secs.count() << "s";
    } else if (mins.count() > 0) {
        oss << mins.count() << "m " << total_secs.count() << "s";
    } else {
        oss << total_secs.count() << "s";
    }
    return oss.str();
}

void printHelp() {
    std::cout
        << "FronterMind Harness CLI/TUI v0.3.0\n\n"
        << "Uso:\n"
        << "  frontermind [opciones]\n\n"
        << "Opciones:\n"
        << "  -h, --help         Muestra esta ayuda\n"
        << "  -v, --version      Muestra la versión instalada\n"
        << "  -d, --dir <ruta>   Establece el workspace inicial\n"
        << "  -u, --url <url>    Sobrescribe el endpoint de inferencia para esta sesión\n"
        << "  -m, --model <name> Sobrescribe el Model ID activo para esta sesión\n";
}

} // namespace

int main(int argc, char* argv[]) {
    std::string workspace = std::filesystem::current_path().string();
    std::string server_url;
    std::string model_name;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            printHelp();
            return 0;
        }
        if (arg == "-v" || arg == "--version") {
            std::cout << "frontermind 0.3.0\n";
            return 0;
        }
        if ((arg == "-d" || arg == "--dir") && i + 1 < argc) {
            workspace = argv[++i];
        } else if ((arg == "-u" || arg == "--url") && i + 1 < argc) {
            server_url = argv[++i];
        } else if ((arg == "-m" || arg == "--model") && i + 1 < argc) {
            model_name = argv[++i];
        }
    }

    const auto session_start = std::chrono::steady_clock::now();

    fm::tui::ModelStore store;
    store.load();

    fm::tui::TuiSession session(workspace);
    std::string initial_api_key;

    if (const auto* active = store.activeModel()) {
        session.setServerUrl(server_url.empty() ? active->endpoint : server_url);
        session.setActiveModel(model_name.empty() ? active->model_id : model_name);
        initial_api_key = active->api_key;
    } else {
        if (!server_url.empty()) session.setServerUrl(server_url);
        if (!model_name.empty()) session.setActiveModel(model_name);
    }

    fm::tui::QtBridge bridge(session);
    bridge.start();
    if (!initial_api_key.empty()) {
        bridge.setApiKey(initial_api_key);
    }

    {
        fm::tui::TuiApp app(session, bridge, store);
        app.run();
    }

    bridge.stop();

    const auto session_end = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(session_end - session_start);
    const auto stats = session.snapshotStats();

    std::cout
        << "\n\033[1;35m◆ FronterMind\033[0m \033[90msesión finalizada\033[0m\n"
        << "  \033[90mDuración:\033[0m   " << formatDuration(elapsed) << "\n"
        << "  \033[90mMensajes:\033[0m   " << (stats.user_messages + stats.assistant_messages)
        << " (" << stats.user_messages << " usuario, " << stats.assistant_messages << " asistente)\n"
        << "  \033[90mTokens:\033[0m     " << stats.total_tokens << "\n"
        << "  \033[90mTools:\033[0m      " << stats.tool_calls << "\n"
        << "  \033[90mWorkspace:\033[0m  " << stats.workspace << "\n\n";

    return 0;
}
