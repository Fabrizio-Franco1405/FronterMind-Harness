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
    std::string author;
    std::string content;
    bool is_error = false;
};

struct SessionStats {
    size_t user_messages = 0;
    size_t assistant_messages = 0;
    size_t tool_calls = 0;
    int total_tokens = 0;
    bool engine_running = false;
    std::string active_model = "Sin configurar";
    std::string server_url;
    std::string workspace;
    std::chrono::steady_clock::time_point started_at;
    int max_context_tokens = 8192;
};

struct SlashCommandResult {
    bool handled = false;
    bool should_exit = false;
    bool clear_backend_memory = false;
    bool start_engine = false;
    bool stop_engine = false;
    std::string new_server_url;
    int new_max_context = 0;
};

class TuiSession {
public:
    using NotifyCallback = std::function<void()>;

    explicit TuiSession(std::string workspace_path);

    void setOnChange(NotifyCallback cb);

    void addMessage(MessageRole role, std::string author, std::string content, bool is_error = false);
    void updateLastAssistant(const std::string& full_content);
    void updateTokens(int prompt_tokens, int completion_tokens, int total_tokens);
    void setGenerating(bool generating);
    void setEngineRunning(bool running);
    void setActiveModel(const std::string& model_name);
    void setServerUrl(const std::string& url);
    void clearHistory();
    void setMaxContextTokens(int max_tokens);

    SlashCommandResult handleSlashCommand(const std::string& input);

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
