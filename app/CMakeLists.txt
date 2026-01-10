# Create the executable
add_executable(docker-rebuild
    main.cpp
    ../src/namespace/pid_namespace.cpp
    ../src/namespace/mount_namespace.cpp
    ../src/namespace/network_namespace.cpp
    ../src/namespace/uts_namespace.cpp
    ../src/namespace/ipc_namespace.cpp
    ../src/namespace/user_namespace.cpp
    ../src/namespace/namespace_manager.cpp
    ../src/container/container.cpp
    ../src/cli/cli_extended.cpp
    ../src/cgroup/cgroup_manager.cpp
    ../src/network/network_manager.cpp
    ../src/image/image_manager.cpp
    ../src/storage/container_storage.cpp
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
