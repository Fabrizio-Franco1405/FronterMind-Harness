find_package(httplib CONFIG REQUIRED) # o Crow / uWebSockets

add_executable(frontermind-server
    main.cpp
    LocalServer.cpp
)

target_link_libraries(frontermind-server PRIVATE
    FronterMind::Core
    httplib::httplib
)

# Copia la carpeta web/ junto al ejecutable al compilar
add_custom_command(TARGET frontermind-server POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/web"
        "$<TARGET_FILE_DIR:frontermind-server>/web"
    COMMENT "Copiando frontend estático web/ al directorio del servidor..."
)
