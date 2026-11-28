#pragma once

#include "IBackend.h"
#include "TuiSession.h"

#include <QCoreApplication>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>

class AgentEngine;
class EngineManager;

namespace fm::tui {

class QtBridge final : public IBackend {
public:
    explicit QtBridge(TuiSession& session);
    ~QtBridge() override;

    void start() override;
    void stop() override;

    void submitPrompt(const std::string& model, const std::string& prompt) override;
    void abortGeneration() override;
    void clearMemory() override;
    void setServerUrl(const std::string& url) override;
    void setWorkspaceDir(const std::string& dir) override;
    void setApiKey(const std::string& api_key) override;
    void startEngine(const std::string& binary_path, const std::string& args) override;
    void stopEngine() override;

private:
    TuiSession& session_;
    std::thread qt_thread_;
    std::mutex init_mutex_;
    std::condition_variable init_cv_;
    QCoreApplication* qt_app_ = nullptr;
    AgentEngine* engine_ = nullptr;
    EngineManager* engine_manager_ = nullptr;
    bool started_ = false;
};

} // namespace fm::tui
