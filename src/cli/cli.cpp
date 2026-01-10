#include "cli.hpp"
#include <cstring>
#include <iostream>
#include <spdlog/spdlog.h>

namespace docker_rebuild::cli {

void printUsage(const char *program_name) {
  std::cout << "Usage: " << program_name
            << " run [OPTIONS] COMMAND [ARGS...]\n";
  std::cout << "\n";
  std::cout << "Run a command in a new container with isolated namespaces.\n";
  std::cout << "\n";
  std::cout << "Options:\n";
  std::cout
      << "  --rootfs PATH       Path to root filesystem (default: none)\n";
  std::cout
      << "  --hostname NAME     Set container hostname (default: container)\n";
  std::cout << "  --no-pid            Disable PID namespace\n";
  std::cout << "  --no-mount          Disable mount namespace\n";
  std::cout << "  --no-network        Disable network namespace\n";
  std::cout << "  --no-uts            Disable UTS namespace\n";
  std::cout << "  --no-ipc            Disable IPC namespace\n";
  std::cout << "  --user              Enable user namespace (rootless)\n";
  std::cout << "  -h, --help          Show this help message\n";
  std::cout << "\n";
  std::cout << "Examples:\n";
  std::cout << "  " << program_name << " run /bin/sh\n";
  std::cout << "  " << program_name
            << " run --hostname mycontainer /bin/ls -la\n";
  std::cout << "  " << program_name
            << " run --rootfs /path/to/rootfs /bin/bash\n";
}

ParsedArgs parseArguments(int argc, char *argv[]) {
  ParsedArgs parsed;
  parsed.hostname = "container";

  if (argc < 2) {
    parsed.help = true;
    return parsed;
  }

  // Check for "run" command
  if (strcmp(argv[1], "run") != 0) {
    if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
      parsed.help = true;
      return parsed;
    }
    spdlog::error("Unknown command: {}", argv[1]);
    spdlog::info("Use '{} run' to start a container", argv[0]);
    parsed.help = true;
    return parsed;
  }

  // Parse options
  int i = 2;
  while (i < argc) {
    if (strcmp(argv[i], "--rootfs") == 0) {
      if (i + 1 < argc) {
        parsed.rootfs_path = argv[++i];
      } else {
        spdlog::error("--rootfs requires a path");
        parsed.help = true;
        return parsed;
      }
    } else if (strcmp(argv[i], "--hostname") == 0) {
      if (i + 1 < argc) {
        parsed.hostname = argv[++i];
      } else {
        spdlog::error("--hostname requires a name");
        parsed.help = true;
        return parsed;
      }
    } else if (strcmp(argv[i], "--no-pid") == 0) {
      parsed.enable_pid = false;
    } else if (strcmp(argv[i], "--no-mount") == 0) {
      parsed.enable_mount = false;
    } else if (strcmp(argv[i], "--no-network") == 0) {
      parsed.enable_network = false;
    } else if (strcmp(argv[i], "--no-uts") == 0) {
      parsed.enable_uts = false;
    } else if (strcmp(argv[i], "--no-ipc") == 0) {
      parsed.enable_ipc = false;
    } else if (strcmp(argv[i], "--user") == 0) {
      parsed.enable_user = true;
    } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
      parsed.help = true;
      return parsed;
    } else {
      // This should be the command
      parsed.command = argv[i];
      // Remaining arguments are command args
      for (int j = i + 1; j < argc; j++) {
        parsed.args.push_back(argv[j]);
      }
      break;
    }
    i++;
  }

  if (parsed.command.empty() && !parsed.help) {
    spdlog::error("No command specified");
    parsed.help = true;
  }

  return parsed;
}

} // namespace docker_rebuild::cli
