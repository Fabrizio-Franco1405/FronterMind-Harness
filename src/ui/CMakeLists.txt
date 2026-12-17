qt_add_library(FrontUI STATIC)

target_sources(FrontUI PRIVATE
    viewmodels/BackendFacade.h
    viewmodels/ChatUiHelper.h
    viewmodels/ChatViewModel.cpp
    viewmodels/ChatViewModel.h
    viewmodels/EngineViewModel.cpp
    viewmodels/EngineViewModel.h
    viewmodels/HubViewModel.cpp
    viewmodels/HubViewModel.h
    viewmodels/I18nManager.cpp
    viewmodels/I18nManager.h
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
        qml/components/UpdateToast.qml
        qml/views/ChatView.qml
        qml/views/SettingsView.qml
        qml/views/HubView.qml
        qml/views/ToolsMcpView.qml
        qml/views/AppearanceView.qml
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/FronterMind/UI"
)

target_include_directories(FrontUI PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/viewmodels"
)

target_link_libraries(FrontUI
    PUBLIC
        Qt6::Quick
        FrontCore
        FrontMarkdownViewer
    PRIVATE
        Qt6::QmlPrivate
        Qt6::QuickDialogs2
        Qt6::Widgets
        Qt6::Network
        qlementine-icons
        Qt6::Svg
)

add_custom_target(check_i18n ALL
    COMMAND ${CMAKE_COMMAND} -P "${CMAKE_SOURCE_DIR}/scripts/check_i18n.cmake"
    COMMENT "Verificando integridad estricta de traducciones i18n (ES/EN)..."
)
add_dependencies(FrontUI check_i18n)

