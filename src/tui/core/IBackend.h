#pragma once

#include <string>

namespace fm::tui {

class IBackend {
public:
    virtual ~IBackend() = default;

    virtual void start() = 0;
    virtual void stop() = 0;

    virtual void submitPrompt(const std::string& model, const std::string& prompt) = 0;
    virtual void abortGeneration() = 0;
    virtual void clearMemory() = 0;
    virtual void setServerUrl(const std::string& url) = 0;
    virtual void setWorkspaceDir(const std::string& dir) = 0;
    virtual void setApiKey(const std::string& api_key) = 0;
    virtual void startEngine(const std::string& binary_path, const std::string& args) = 0;
    virtual void stopEngine() = 0;
};

} // namespace fm::tui
