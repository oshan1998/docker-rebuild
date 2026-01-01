#include <spdlog/spdlog.h>
#include "../src/namespace/pid_namespace.hpp"  // adjust include path as needed

int main() {
    spdlog::info("Docker Rebuild - Starting application");

    docker_rebuild::namespace_::PidNamespace pidNs;

    if (!pidNs.create()) {
        spdlog::error("Failed to create PID namespace");
        return 1;
    }

    // TODO: fork/exec container process here, so it sees PID 1, etc.
    // pid_t child = fork();
    // if (child == 0) { /* child logic inside new PID namespace */ }

    spdlog::info("Namespace setup done");
    return 0;
}