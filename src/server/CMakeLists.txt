cmake_minimum_required(VERSION 3.28)

find_package(httplib QUIET)
if(NOT httplib_FOUND)
    FetchContent_Declare(
        httplib
        GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
        GIT_TAG v0.18.3
    )
    FetchContent_MakeAvailable(httplib)
endif()

find_package(nlohmann_json QUIET)
if(NOT nlohmann_json_FOUND)
    FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG v3.11.3
    )
    FetchContent_MakeAvailable(nlohmann_json)
endif()

add_library(frontermind_server_lib STATIC
    ServerConfig.h
    WebServer.h
    WebServer.cpp
)

target_include_directories(frontermind_server_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(frontermind_server_lib PUBLIC cxx_std_23)
target_link_libraries(frontermind_server_lib
    PUBLIC
        httplib::httplib
        nlohmann_json::nlohmann_json
        # Cuando frontermind_core esté listo sin Qt, lo enlazas aquí:
        # frontermind_core
)

add_executable(frontermind-server main.cpp)
target_link_libraries(frontermind-server PRIVATE frontermind_server_lib)
