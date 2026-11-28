#pragma once

#include <chrono>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

namespace fm::tui {

enum class MessageRole {
    System,
    User,
    Assistant,
    Tool
};

struct ChatEntry {
    MessageRole role;
    std::string author;     // Ej: "you", "frontermind", "read_file"
    std::string content;
    bool is_error = false;
};

struct SessionStats {
    size_t user_messages = 0;
    size_t assistant_messages = 0;
    size_t tool_calls = 0;
    std::string active_model = "local / auto";
    std::string workspace;
    std::chrono::steady_clock::time_point started_at;
};

class TuiSession {
public:
    using NotifyCallback = std::function<void()>;

    explicit TuiSession(std::string workspace_path);

    void setOnChange(NotifyCallback cb);

    // Mutaciones thread-safe (pueden llamarse desde el hilo de FrontCore)
    void addMessage(MessageRole role, std::string author, std::string content, bool is_error = false);
    void appendToLastAssistant(const std::string& token_chunk);
    void setGenerating(bool generating);
    void setActiveModel(const std::string& model_name);
    void clearHistory();

    // Comandos /slash: devuelve true si fue un comando manejado localmente
    // out_should_exit se pone en true si el usuario escribió /exit o /quit
    bool handleSlashCommand(const std::string& input, bool& out_should_exit);

    // Lectura segura para el renderizado FTXUI
    std::vector<ChatEntry> snapshotMessages() const;
    SessionStats snapshotStats() const;
    bool isGenerating() const;

private:
    void notify();

    mutable std::mutex mutex_;
    std::vector<ChatEntry> messages_;
    SessionStats stats_;
    bool generating_ = false;
    NotifyCallback on_change_;
};

} // namespace fm::tui
