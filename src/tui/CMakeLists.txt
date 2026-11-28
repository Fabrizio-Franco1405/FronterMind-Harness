add_executable(frontermind-cli
    main.cpp
    core/TuiSession.h
    core/TuiSession.cpp
    core/QtBridge.h
    core/QtBridge.cpp
    ui/TuiTheme.h
    ui/TuiApp.h
    ui/TuiApp.cpp
)

set_target_properties(frontermind-cli PROPERTIES
    OUTPUT_NAME "frontermind"
)

target_include_directories(frontermind-cli PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/ui
)

target_link_libraries(frontermind-cli PRIVATE
    FronterMind::Core
    ftxui::screen
    ftxui::dom
    ftxui::component
)
