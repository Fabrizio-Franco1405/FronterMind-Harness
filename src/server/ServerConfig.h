#pragma once

#include <cstdint>
#include <string>

namespace frontermind::server {

struct ServerConfig {
    std::string host = "127.0.0.1"; // Cambiar a "0.0.0.0" con --lan
    uint16_t port = 8080;
    std::string webRoot = "web";
    std::string authPin;            // Vacío = sin auth en localhost; 4 dígitos en LAN
};

} // namespace frontermind::server
