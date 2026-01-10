#include "cli_extended.hpp"
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <spdlog/spdlog.h>

namespace docker_rebuild::cli {

void printUsage(const char *program_name) {
  std::cout << "Usage: " << program_name << " COMMAND [OPTIONS]\n";
  std::cout << "\n";
  std::cout << "Commands:\n";
  std::cout << "  run       Run a command in a new container\n";
  std::cout << "  ps        List containers\n";
  std::cout << "  stop      Stop a running container\n";
  std::cout << "  rm        Remove a container\n";
  std::cout << "  images    List images\n";
  std::cout << "  pull      Pull an image\n";
  std::cout << "  rmi       Remove an image\n";
  std::cout << "  help      Show help\n";
  std::cout << "\n";
  std::cout << "Use '" << program_name
            << " help COMMAND' for more information on a command.\n";
}

void printHelp(const char *program_name) {
  printUsage(program_name);
  std::cout << "\n";
  std::cout << "Examples:\n";
  std::cout << "  " << program_name << " run /bin/sh\n";
  std::cout << "  " << program_name << " run ubuntu:latest /bin/bash\n";
  std::cout << "  " << program_name
            << " run -d ubuntu:latest /bin/bash  # Run in background\n";
  std::cout << "  " << program_name
            << " run --name mycontainer ubuntu:latest /bin/ls -la\n";
  std::cout << "  " << program_name
            << " run --cpu 50 --memory 512 ubuntu:latest /bin/bash\n";
  std::cout << "  " << program_name << " ps\n";
  std::cout << "  " << program_name << " stop <container_id>\n";
  std::cout << "  " << program_name << " rm <container_id>\n";
  std::cout << "  " << program_name << " images\n";
  std::cout << "  " << program_name << " pull ubuntu:latest\n";
}

ParsedCommand parseCommand(int argc, char *argv[]) {
  ParsedCommand parsed;

  if (argc < 2) {
    parsed.help = true;
    return parsed;
  }

  // Parse main command
  std::string cmd = argv[1];
  if (cmd == "run") {
    parsed.type = CommandType::RUN;
  } else if (cmd == "ps") {
    parsed.type = CommandType::PS;
    return parsed;
  } else if (cmd == "stop") {
    parsed.type = CommandType::STOP;
    if (argc < 3) {
      spdlog::error("stop requires container ID");
      parsed.help = true;
      return parsed;
    }
    parsed.container_id = argv[2];
    return parsed;
  } else if (cmd == "rm") {
    parsed.type = CommandType::RM;
    if (argc < 3) {
      spdlog::error("rm requires container ID");
      parsed.help = true;
      return parsed;
    }
    parsed.container_id = argv[2];
    return parsed;
  } else if (cmd == "images") {
    parsed.type = CommandType::IMAGES;
    return parsed;
  } else if (cmd == "pull") {
    parsed.type = CommandType::PULL;
    if (argc < 3) {
      spdlog::error("pull requires image name");
      parsed.help = true;
      return parsed;
    }
    parsed.image = argv[2];
    return parsed;
  } else if (cmd == "rmi") {
    parsed.type = CommandType::RMI;
    if (argc < 3) {
      spdlog::error("rmi requires image name");
      parsed.help = true;
      return parsed;
    }
    parsed.image = argv[2];
    return parsed;
  } else if (cmd == "help" || cmd == "-h" || cmd == "--help") {
    parsed.type = CommandType::HELP;
    parsed.help = true;
    return parsed;
  } else {
    spdlog::error("Unknown command: {}", cmd);
    parsed.help = true;
    return parsed;
  }

  // Parse run command options
  if (parsed.type == CommandType::RUN) {
    parsed.hostname = "container";
    int i = 2;
    while (i < argc) {
      if (strcmp(argv[i], "--name") == 0) {
        if (i + 1 < argc) {
          parsed.container_name = argv[++i];
        } else {
          spdlog::error("--name requires a name");
          parsed.help = true;
          return parsed;
        }
      } else if (strcmp(argv[i], "--rootfs") == 0) {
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
      } else if (strcmp(argv[i], "--cpu") == 0) {
        if (i + 1 < argc) {
          parsed.cpu_percent = std::atoi(argv[++i]);
        } else {
          spdlog::error("--cpu requires a percentage");
          parsed.help = true;
          return parsed;
        }
      } else if (strcmp(argv[i], "--memory") == 0 ||
                 strcmp(argv[i], "-m") == 0) {
        if (i + 1 < argc) {
          parsed.memory_mb = std::atoll(argv[++i]);
        } else {
          spdlog::error("--memory requires a size in MB");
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
      } else if (strcmp(argv[i], "-d") == 0 ||
                 strcmp(argv[i], "--detach") == 0) {
        parsed.detach = true;
      } else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
        parsed.help = true;
        return parsed;
      } else {
        // Check if this looks like an image name
        std::string arg = argv[i];
        bool is_image = false;

        // If it contains ':', it's definitely an image (e.g., ubuntu:latest)
        if (arg.find(':') != std::string::npos) {
          is_image = true;
        }
        // If it doesn't start with '/' and there's a next argument, it might be
        // an image (e.g., "ubuntu /bin/bash" where ubuntu is image, /bin/bash
        // is command)
        else if (arg[0] != '/' && i + 1 < argc) {
          // Check if next argument looks like a command (starts with '/' or is
          // a common command)
          std::string next_arg = argv[i + 1];
          if (next_arg[0] == '/' || next_arg == "sh" || next_arg == "bash" ||
              next_arg == "ls" || next_arg.find('/') != std::string::npos) {
            is_image = true;
          }
        }

        if (is_image) {
          // This is an image name
          parsed.image = arg;
          i++;
          // Next argument should be the command
          if (i < argc) {
            parsed.command = argv[i];
            // Remaining arguments are command args
            for (int j = i + 1; j < argc; j++) {
              parsed.args.push_back(argv[j]);
            }
          } else {
            // Image specified but no command - use default shell
            parsed.command = "/bin/sh";
          }
        } else {
          // This is the command (starts with '/' or no image detected)
          parsed.command = argv[i];
          // Remaining arguments are command args
          for (int j = i + 1; j < argc; j++) {
            parsed.args.push_back(argv[j]);
          }
        }
        break;
      }
      i++;
    }

    if (parsed.command.empty() && !parsed.help) {
      spdlog::error("No command specified");
      parsed.help = true;
    }
  }

  return parsed;
}

} // namespace docker_rebuild::cli
