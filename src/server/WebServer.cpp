#include "WebServer.h"
#include <nlohmann/json.hpp>
#include <iostream>
#include <thread>
#include <chrono>

using json = nlohmann::json;

namespace frontermind::server {

WebServer::WebServer(ServerConfig config)
    : m_config(std::move(config)),
      m_server(std::make_unique<httplib::Server>()) {}

WebServer::~WebServer() {
    stop();
}

bool WebServer::isAuthorized(const httplib::Request& req) const {
    if (m_config.authPin.empty()) {
        return true;
    }
    if (req.has_header("X-FronterMind-Pin") &&
        req.get_header_value("X-FronterMind-Pin") == m_config.authPin) {
        return true;
    }
    return false;
}

void WebServer::setupMiddleware() {
    // CORS básico para desarrollo y acceso LAN
    m_server->set_default_headers({
        {"Access-Control-Allow-Origin", "*"},
        {"Access-Control-Allow-Methods", "GET, POST, OPTIONS"},
        {"Access-Control-Allow-Headers", "Content-Type, X-FronterMind-Pin"}
    });

    m_server->Options(R"(/api/.*)", [](const httplib::Request&, httplib::Response& res) {
        res.status = 204;
    });

    // Servir frontend estático desde web/
    if (!m_config.webRoot.empty()) {
        m_server->set_mount_point("/", m_config.webRoot);
    }
}

void WebServer::setupRoutes() {
    // 1. Estado del servidor y motor
    m_server->Get("/api/health", [this](const httplib::Request&, httplib::Response& res) {
        json payload = {
            {"status", "ok"},
            {"engine", "idle"},
            {"authRequired", !m_config.authPin.empty()}
        };
        res.set_content(payload.dump(), "application/json");
    });

    // 2. Lista de modelos (placeholder listo para conectar a IModelRegistry en core)
    m_server->Get("/api/models", [this](const httplib::Request& req, httplib::Response& res) {
        if (!isAuthorized(req)) {
            res.status = 401;
            res.set_content(R"({"error":"Unauthorized"})", "application/json");
            return;
        }

        json payload = {
            {"models", json::array()}
        };
        res.set_content(payload.dump(), "application/json");
    });

    // 3. Streaming de chat vía SSE (placeholder listo para conectar a IChatService en core)
    m_server->Post("/api/chat", [this](const httplib::Request& req, httplib::Response& res) {
        if (!isAuthorized(req)) {
            res.status = 401;
            res.set_content(R"({"error":"Unauthorized"})", "application/json");
            return;
        }

        res.set_chunked_content_provider(
            "text/event-stream",
            [](size_t /*offset*/, httplib::DataSink& sink) {
                const std::string chunk = "data: {\"token\":\"Servidor FronterMind listo.\"}\n\n";
                sink.write(chunk.data(), chunk.size());

                const std::string done = "data: [DONE]\n\n";
                sink.write(done.data(), done.size());
                sink.done();
                return true;
            }
        );
    });
}

bool WebServer::start() {
    setupMiddleware();
    setupRoutes();

    m_running = true;
    std::cout << "[FronterMind Server] Escuchando en http://"
              << m_config.host << ":" << m_config.port << "\n";
    if (!m_config.authPin.empty()) {
        std::cout << "[FronterMind Server] PIN de acceso LAN: " << m_config.authPin << "\n";
    }

    return m_server->listen(m_config.host, m_config.port);
}

void WebServer::stop() {
    if (m_running.exchange(false) && m_server) {
        m_server->stop();
    }
}

} // namespace frontermind::server
