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

void TuiSession::updateLastAssistant(const std::string& full_content) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (messages_.empty() || messages_.back().role != MessageRole::Assistant) {
            messages_.push_back({MessageRole::Assistant, "Frontermind", full_content, false});
            stats_.assistant_messages++;
        } else {
            messages_.back().content = full_content;
        }
    }
    notify();
}

void TuiSession::updateTokens(int /*prompt_tokens*/, int /*completion_tokens*/, int total_tokens) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stats_.total_tokens = total_tokens;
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

void TuiSession::setServerUrl(const std::string& url) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stats_.server_url = url;
    }
    notify();
}

void TuiSession::clearHistory() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        messages_.clear();
        stats_.total_tokens = 0;
        messages_.push_back({MessageRole::System, "System", "Historial y memoria limpiados.", false});
    }
    notify();
}

SlashCommandResult TuiSession::handleSlashCommand(const std::string& input) {
    SlashCommandResult res;
    if (input.empty() || input[0] != '/') return res;
    res.handled = true;

    if (input == "/exit" || input == "/quit" || input == "/q") {
        res.should_exit = true;
        return res;
    }

    if (input == "/clear") {
        clearHistory();
        res.clear_backend_memory = true;
        return res;
    }

    if (input == "/help") {
        addMessage(MessageRole::System, "help",
            "Comandos disponibles:\n"
            "  /help          Muestra esta ayuda\n"
            "  /clear         Limpia historial y memoria del agente\n"
            "  /status        Muestra workspace, endpoint, modelo y tokens\n"
            "  /model <name>  Cambia el modelo activo\n"
            "  /url <http..>  Cambia el endpoint de inferencia\n"
            "  /exit          Cierra la sesión y muestra el resumen\n"
            "Atajos: [Enter] Enviar | [PgUp/PgDn] Scroll | [Esc] Detener | [Ctrl+C] Salir");
        return res;
    }

    if (input == "/status") {
        auto s = snapshotStats();
        auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::steady_clock::now() - s.started_at).count();
        addMessage(MessageRole::System, "status",
            "Workspace: " + s.workspace +
            "\nEndpoint:  " + s.server_url +
            "\nModelo:    " + s.active_model +
            " | Tokens: " + std::to_string(s.total_tokens) +
            " | Tools: " + std::to_string(s.tool_calls) +
            " | Activo: " + std::to_string(elapsed) + "s");
        return res;
    }

    if (input.rfind("/model ", 0) == 0 && input.size() > 7) {
        std::string new_model = input.substr(7);
        setActiveModel(new_model);
        addMessage(MessageRole::System, "system", "Modelo activo actualizado a: " + new_model);
        return res;
    }

    if (input.rfind("/url ", 0) == 0 && input.size() > 5) {
        std::string new_url = input.substr(5);
        setServerUrl(new_url);
        res.new_server_url = new_url;
        addMessage(MessageRole::System, "system", "Endpoint actualizado a: " + new_url);
        return res;
    }

    if (input.rfind("/ctx ", 0) == 0 && input.size() > 5) {
        try {
            int val = std::stoi(input.substr(5));
            if (val >= 512) {
                setMaxContextTokens(val);
                res.new_max_context = val;
                addMessage(MessageRole::System, "System", "Límite de contexto actualizado a " + std::to_string(val) + " tokens.");
                return res;
            }
        } catch (...) {}
        addMessage(MessageRole::System, "Error", "Uso: /ctx <tokens> (ej. /ctx 16384)", true);
        return res;
    }

    if (input == "/start") {
        res.start_engine = true;
        return res;
    }
    if (input == "/stop") {
        res.stop_engine = true;
        return res;
    }

    addMessage(MessageRole::System, "System", "Comando desconocido: " + input + " (usa /help)", true);
    return res;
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

void TuiSession::setEngineRunning(bool running) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stats_.engine_running = running;
    }
    notify();
}

void TuiSession::setMaxContextTokens(int max_tokens) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        stats_.max_context_tokens = std::max(512, max_tokens);
    }
    notify();
}

} // namespace fm::tui
