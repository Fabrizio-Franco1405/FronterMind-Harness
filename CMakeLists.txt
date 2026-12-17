cmake_minimum_required(VERSION 3.28)

if(UNIX AND NOT APPLE)
    set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD "f35a9ac6-8463-4d38-8eec-5d6008153e7d")
endif()

project(FronterMind-Harness VERSION 0.3.0 LANGUAGES CXX)

# --- Interruptores de módulos ---
option(FM_BUILD_DESKTOP "Compilar aplicación de escritorio (Qt6/QML)" ON)
option(FM_BUILD_TUI     "Compilar interfaz de terminal (FTXUI)" OFF)
option(FM_BUILD_SERVER  "Compilar servidor web local (localhost)" OFF)

# 1. Cargar librerías externas ANTES de activar CMAKE_CXX_MODULE_STD
set(FETCHCONTENT_BASE_DIR "${CMAKE_SOURCE_DIR}/.deps-cache" CACHE PATH "" FORCE)
include(FetchContent)

if(FM_BUILD_DESKTOP)
    FetchContent_Declare(
        qlementine-icons
        GIT_REPOSITORY "https://github.com/oclero/qlementine-icons.git"
        GIT_TAG        v1.16.1
    )
    FetchContent_MakeAvailable(qlementine-icons)
endif()

if(FM_BUILD_TUI)
    FetchContent_Declare(
        ftxui
        GIT_REPOSITORY "https://github.com/ArthurSonzogni/FTXUI.git"
        GIT_TAG        v5.0.0
    )
    FetchContent_MakeAvailable(ftxui)
endif()

if(FM_BUILD_SERVER)
    FetchContent_Declare(
        httplib
        GIT_REPOSITORY "https://github.com/yhirose/cpp-httplib.git"
        GIT_TAG        v0.18.3
    )
    FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY "https://github.com/nlohmann/json.git"
        GIT_TAG        v3.11.3
    )
    FetchContent_MakeAvailable(httplib nlohmann_json)
endif()

# 2. Estándar C++23 y módulos solo para los objetivos propios del proyecto
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(UNIX AND NOT APPLE)
    set(CMAKE_CXX_MODULE_STD ON)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        add_compile_options(-Wno-reserved-module-identifier)
    endif()
elseif(MSVC)
    add_compile_options(/utf-8)
endif()

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# 3. Dependencias base (requeridas por FrontCore)
find_package(Qt6 REQUIRED COMPONENTS Core Network)
qt_standard_project_setup(REQUIRES 6.5)

# --- Base obligatoria (siempre se compila) ---
add_subdirectory(src/platform)
add_subdirectory(src/core)

# --- Módulo Desktop (Qt6 / QML / MarkdownViewer) ---
if(FM_BUILD_DESKTOP)
    find_package(Qt6 REQUIRED COMPONENTS Quick Qml QmlPrivate QuickControls2 QuickDialogs2 Svg Widgets)
    qt_policy(SET QTP0001 NEW)
    qt_policy(SET QTP0004 NEW)

    if(WIN32)
        find_package(cmark-gfm CONFIG REQUIRED)
        find_package(cmark-gfm-extensions CONFIG REQUIRED)
    endif()

    add_subdirectory(src/libs/MarkdownViewer)
    add_subdirectory(src/ui)
    add_subdirectory(src/app)

    if(WIN32)
        set_target_properties(FronterMind PROPERTIES WIN32_EXECUTABLE $<CONFIG:Release>)
    endif()
endif()

# --- Módulo Terminal (TUI / CLI) ---
if(FM_BUILD_TUI)
    add_subdirectory(src/tui)
endif()

# --- Módulo Servidor Web Local (Localhost) ---
if(FM_BUILD_SERVER)
    add_subdirectory(src/server)
endif()

# --- REGLAS DE INSTALACIÓN Y EMPAQUETADO (LINUX / WINDOWS) ---
if(FM_BUILD_DESKTOP)
    install(TARGETS FronterMind
        RUNTIME DESTINATION usr/bin
        BUNDLE DESTINATION .
    )

    install(FILES "${CMAKE_SOURCE_DIR}/assets/icons/frontermind-icon_negative@256x256.png"
        DESTINATION usr/share/icons/hicolor/256x256/apps
        RENAME frontermind.png
        OPTIONAL
    )
endif()

if(FM_BUILD_TUI)
    install(TARGETS frontermind-cli
        RUNTIME DESTINATION usr/bin
    )
endif()

if(FM_BUILD_SERVER)
    install(TARGETS frontermind-server
        RUNTIME DESTINATION usr/bin
    )
    install(DIRECTORY "${CMAKE_SOURCE_DIR}/web"
        DESTINATION usr/share/frontermind
        OPTIONAL
    )
endif()

set(CPACK_PACKAGE_NAME "frontermind-harness")
set(CPACK_PACKAGE_VENDOR "Fabrizio Franco")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "FronterMind - Local AI Agent Harness en C++23 y Qt6")
set(CPACK_PACKAGE_VERSION_MAJOR "${PROJECT_VERSION_MAJOR}")
set(CPACK_PACKAGE_VERSION_MINOR "${PROJECT_VERSION_MINOR}")
set(CPACK_PACKAGE_VERSION_PATCH "${PROJECT_VERSION_PATCH}")
set(CPACK_PACKAGE_CONTACT "fabrizio@frontermind.local")
set(CPACK_PACKAGING_INSTALL_PREFIX "/")

if(UNIX AND NOT APPLE)
    set(CPACK_GENERATOR "TGZ;DEB")
    set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "amd64")
    set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
    set(CPACK_DEBIAN_PACKAGE_DEPENDS "libqt6core6, libqt6gui6, libqt6qml6, libqt6quick6, libqt6network6, libqt6svg6, libcmark-gfm0.29.0.gfm.13")
endif()

include(CPack)

