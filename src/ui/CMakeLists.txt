# ============================================================================
# ARCHIVO: src/ui/CMakeLists.txt
# MÓDULO: Capa de Presentación MVVM (ViewModels C++ + Vistas QML)
# ============================================================================
qt_add_library(FrontUI STATIC)

# --- SECCIÓN 1: FUENTES DE LOS VIEWMODELS (1 POR MÓDULO/VISTA) ---
target_sources(FrontUI PRIVATE
    viewmodels/BackendFacade.h
    viewmodels/ChatUiHelper.h
    viewmodels/ChatViewModel.cpp
    viewmodels/ChatViewModel.h
    viewmodels/EngineViewModel.cpp
    viewmodels/EngineViewModel.h
    viewmodels/McpViewModel.cpp
    viewmodels/McpViewModel.h
    viewmodels/TelemetryViewModel.cpp
    viewmodels/TelemetryViewModel.h
    viewmodels/ThemeManager.cpp
    viewmodels/ThemeManager.h
    viewmodels/IconImageProvider.cpp
    viewmodels/IconImageProvider.h
    viewmodels/UpdateViewModel.cpp
    viewmodels/UpdateViewModel.h
    viewmodels/ChatMessageModel.h
)

# --- SECCIÓN 2: MÓDULO QML (VISTAS Y COMPONENTES) ---
qt_add_qml_module(FrontUI
    URI FronterMind.UI
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/components/Sidebar.qml
        qml/components/NavButton.qml
        qml/components/StatusBar.qml
        qml/components/ChatInput.qml
        qml/components/Icon.qml
        qml/views/ChatView.qml
        qml/views/SettingsView.qml
        qml/views/ToolsMcpView.qml
        qml/views/AppearanceView.qml
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/FronterMind/UI"
)

# --- SECCIÓN 3: DIRECTORIOS DE INCLUSIÓN ---
target_include_directories(FrontUI PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/viewmodels"
)

# --- SECCIÓN 4: ENLACE DE LIBRERÍAS ---
target_link_libraries(FrontUI
    PUBLIC
        Qt6::Quick
        FrontCore
        FrontMarkdownViewer
    PRIVATE
        Qt6::QmlPrivate
        Qt6::QuickDialogs2
        Qt6::Network
        qlementine-icons
        Qt6::Svg
)
