#include "QtBridge.h"
#include "TuiApp.h"
#include "TuiSession.h"

#include <chrono>
#include <filesystem>
#include <iomanip>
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
        << "  -h, --help        Muestra esta ayuda\n"
        << "  -v, --version     Muestra la versión instalada\n"
        << "  -d, --dir <ruta>  Establece el workspace inicial\n";
}

} // namespace

int main(int argc, char* argv[]) {
    std::string workspace = std::filesystem::current_path().string();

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
        }
    }

    const auto session_start = std::chrono::steady_clock::now();

    fm::tui::TuiSession session(workspace);
    fm::tui::QtBridge bridge(session);
    bridge.start();

    {
        fm::tui::TuiApp app(session, bridge);
        app.run(); // Oculta la terminal, corre la TUI y restaura la terminal al salir
    }

    bridge.stop();

    const auto session_end = std::chrono::steady_clock::now();
    const auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(session_end - session_start);
    const auto stats = session.snapshotStats();

    // Resumen limpio al volver a la terminal (estilo Claude Code / OpenCode)
    std::cout
        << "\n\033[1;35m◆ FronterMind\033[0m \033[90msesión finalizada\033[0m\n"
        << "  \033[90mDuración:\033[0m   " << formatDuration(elapsed) << "\n"
        << "  \033[90mMensajes:\033[0m   " << (stats.user_messages + stats.assistant_messages)
        << " (" << stats.user_messages << " usuario, " << stats.assistant_messages << " asistente)\n"
        << "  \033[90mTools:\033[0m      " << stats.tool_calls << "\n"
        << "  \033[90mWorkspace:\033[0m  " << stats.workspace << "\n\n";

    return 0;
}
