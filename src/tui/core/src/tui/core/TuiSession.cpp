#include "TuiSession.h"

namespace fm::tui {

TuiSession::TuiSession(std::string workspace_path) {
    stats_.workspace = std::move(workspace_path);
    stats_.started_at = std::chrono::steady_clock::now();

    messages_.push_back({
        MessageRole::System,
        "system",
        "FronterMind Harness v0.3.0 listo. Escribe tu prompt o usa /help para ver comandos.",
        false
    });
}

void TuiSession::setOnChange(NotifyCallback cb) {
    std::lock_guard<std::mutex> lock(mutex_);
    on_change_ = std::move(cb);
}

void TuiSession::addMessage(MessageRole role, std::string author, std::string content, bool is_error) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        messages_.push_back({role, std::move(author), std::move(content), is_error});
        if (role == MessageRole::User) stats_.user_messages++;
        else if (role == MessageRole::Assistant) stats_.assistant_messages++;
        else if (role == MessageRole::Tool) stats_.tool_calls++;
    }
    notify();
}

void TuiSession::appendToLastAssistant(const std::string& token_chunk) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (messages_.empty() || messages_.back().role != MessageRole::Assistant) {
            messages_.push_back({MessageRole::Assistant, "frontermind", token_chunk, false});
            stats_.assistant_messages++;
        } else {
            messages_.back().content += token_chunk;
        }
    }
    notify();
}

void TuiSession::setGenerating(bool generating) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        generating_ = generating;
    }
    notify();
}

void TuiSession::setActiveModel(const std::string& model_name) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stats_.active_model = model_name;
    }
    notify();
}

void TuiSession::clearHistory() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        messages_.clear();
        messages_.push_back({MessageRole::System, "system", "Historial limpiado.", false});
    }
    notify();
}

bool TuiSession::handleSlashCommand(const std::string& input, bool& out_should_exit) {
    out_should_exit = false;
    if (input.empty() || input[0] != '/') return false;

    if (input == "/exit" || input == "/quit" || input == "/q") {
        out_should_exit = true;
        return true;
    }

    if (input == "/clear") {
        clearHistory();
        return true;
    }

    if (input == "/help") {
        addMessage(MessageRole::System, "help",
            "Comandos disponibles:\n"
            "  /help          Muestra esta ayuda\n"
            "  /clear         Limpia el historial de pantalla\n"
            "  /status        Muestra workspace, modelo y estadísticas\n"
            "  /model <name>  Cambia el nombre del modelo activo\n"
            "  /exit          Cierra la sesión y muestra el resumen\n"
            "Atajos: [Enter] Enviar | [PgUp/PgDn] Scroll | [Ctrl+C] Salir");
        return true;
    }

    if (input == "/status") {
        auto s = snapshotStats();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - s.started_at).count();
        addMessage(MessageRole::System, "status",
            "Workspace: " + s.workspace +
            " | Modelo: " + s.active_model +
            " | Mensajes: " + std::to_string(s.user_messages + s.assistant_messages) +
            " | Tools: " + std::to_string(s.tool_calls) +
            " | Activo: " + std::to_string(elapsed) + "s");
        return true;
    }

    if (input.rfind("/model ", 0) == 0 && input.size() > 7) {
        std::string new_model = input.substr(7);
        setActiveModel(new_model);
        addMessage(MessageRole::System, "system", "Modelo activo actualizado a: " + new_model);
        return true;
    }

    addMessage(MessageRole::System, "system", "Comando desconocido: " + input + " (usa /help)", true);
    return true;
}

std::vector<ChatEntry> TuiSession::snapshotMessages() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return messages_;
}

SessionStats TuiSession::snapshotStats() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return stats_;
}

bool TuiSession::isGenerating() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return generating_;
}

void TuiSession::notify() {
    NotifyCallback cb;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        cb = on_change_;
    }
    if (cb) cb();
}

} // namespace fm::tui
