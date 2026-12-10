#pragma once

#include "ServerConfig.h"
#include <httplib.h>
#include <atomic>
#include <memory>

namespace frontermind::server {

class WebServer {
public:
    explicit WebServer(ServerConfig config);
    ~WebServer();

    // Inicia el servidor (bloqueante hasta llamar a stop())
    bool start();
    void stop();

private:
    void setupMiddleware();
    void setupRoutes();
    bool isAuthorized(const httplib::Request& req) const;

    ServerConfig m_config;
    std::unique_ptr<httplib::Server> m_server;
    std::atomic<bool> m_running{false};
};

} // namespace frontermind::server
