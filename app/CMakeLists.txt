# Create the executable
add_executable(docker-rebuild
    main.cpp
    ../src/namespace/pid_namespace.cpp
)

# Tell it where to find header files
target_include_directories(docker-rebuild
    PRIVATE
        ${CMAKE_SOURCE_DIR}/src
)

# Link libraries (spdlog for logging)
target_link_libraries(docker-rebuild
    PRIVATE
        spdlog::spdlog
)
