#include "WebServer.h"
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>
#include <thread>

namespace {

frontermind::server::WebServer* g_server = nullptr;

void handleSignal(int) {
    if (g_server) {
        g_server->stop();
    }
}

std::string generatePin() {
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<int> dist(1000, 9999);
    return std::to_string(dist(gen));
}

void openBrowser(const std::string& url) {
    std::thread([url]() {
        std::this_thread::sleep_for(std::chrono::milliseconds(250));
#ifdef _WIN32
        std::string cmd = "start " + url;
#else
        std::string cmd = "xdg-open " + url + " >/dev/null 2>&1 &";
#endif
        std::system(cmd.c_str());
    }).detach();
}

} // namespace

int main(int argc, char* argv[]) {
    frontermind::server::ServerConfig config;
    bool autoOpen = true;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--lan") {
            config.host = "0.0.0.0";
            config.authPin = generatePin();
        } else if (arg == "--port" && i + 1 < argc) {
            config.port = static_cast<uint16_t>(std::stoi(argv[++i]));
        } else if (arg == "--web-root" && i + 1 < argc) {
            config.webRoot = argv[++i];
        } else if (arg == "--no-open") {
            autoOpen = false;
        }
    }

    frontermind::server::WebServer server(config);
    g_server = &server;
    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);

    if (autoOpen) {
        std::string displayHost = (config.host == "0.0.0.0") ? "127.0.0.1" : config.host;
        openBrowser("http://" + displayHost + ":" + std::to_string(config.port));
    }

    return server.start() ? 0 : 1;
}
