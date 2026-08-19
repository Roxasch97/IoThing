#include "runtime_config.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>

namespace ioting::config {
RuntimeConfig apply_environment(RuntimeConfig cfg) {
  if (const char* val = std::getenv("IOTING_DEVICE_PATH");
      val != nullptr && val[0] != '\0') {
    cfg.device_path = val;
  }

  if (const char* val = std::getenv("IOTING_TRANSPORT_TYPE");
      val != nullptr && val[0] != '\0') {
    std::string transport_type_str = val;
    if (transport_type_str == "stdout") {
      cfg.transport_type = TransportType::stdout_transport;
    } else if (transport_type_str == "http") {
      cfg.transport_type = TransportType::http;
    } else {
      throw std::runtime_error("Invalid IOTING_TRANSPORT_TYPE: " +
                               transport_type_str);
    }
  }

  if (const char* val = std::getenv("IOTING_INTERVAL_SECONDS");
      val != nullptr) {
    try {
      auto interval = std::stoi(val);
      if (interval <= 0)
        throw std::runtime_error("IOTING_INTERVAL_SECONDS must be > 0");
      cfg.interval_seconds = interval;
    } catch (const std::invalid_argument&) {
      throw std::runtime_error("IOTING_INTERVAL_SECONDS must be an integer");
    } catch (const std::out_of_range&) {
      throw std::runtime_error("IOTING_INTERVAL_SECONDS is out of range");
    }
  }

  return cfg;
}

RuntimeConfig apply_cli_args(RuntimeConfig cfg, int argc, char** argv) {
  auto next_arg = [&](int& i) -> std::string {
    if (i + 1 >= argc)
      throw std::runtime_error("missing value for " + std::string(argv[i]));
    return argv[++i];
  };
  for (int i = 1; i < argc; ++i) {
    const std::string arg = argv[i];
    if (arg == "--device-path") {
      cfg.device_path = next_arg(i);
    } else if (arg == "--interval-seconds") {
      try {
        cfg.interval_seconds = std::stoi(next_arg(i));
        if (cfg.interval_seconds <= 0)
          throw std::runtime_error("interval must be > 0");
      } catch (const std::invalid_argument&) {
        throw std::runtime_error("interval must be an integer");
      } catch (const std::out_of_range&) {
        throw std::runtime_error("interval is out of range");
      }
    } else if (arg == "--once") {
      cfg.once = true;
    } else if (arg == "--transport-type") {
      std::string transport_type_str = next_arg(i);
      if (transport_type_str == "stdout") {
        cfg.transport_type = TransportType::stdout_transport;
      } else if (transport_type_str == "http") {
        cfg.transport_type = TransportType::http;
      } else {
        throw std::runtime_error("Invalid transport type: " +
                                 transport_type_str);
      }
    } else {
      print_usage(argv[0]);
      throw std::runtime_error("Invalid command line argument: " + arg);
    }
  }
  return cfg;
}

void print_usage(const char* program_name) {
  std::cerr << "Usage: " << program_name
            << " [--device-path <path>] [--interval-seconds <n>] [--once] "
               "[--transport-type <type>]\n";
}

}  // namespace ioting::config