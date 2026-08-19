#pragma once

#include <string>

namespace ioting::config {

enum class TransportType { stdout_transport, http };

struct RuntimeConfig {
  std::string device_path = "/sys/bus/iio/devices/iio:device0";
  int interval_seconds = 5;
  bool once = false;
  TransportType transport_type = TransportType::stdout_transport;
};

[[nodiscard]] RuntimeConfig apply_environment(RuntimeConfig cfg);
[[nodiscard]] RuntimeConfig apply_cli_args(RuntimeConfig cfg, int argc,
                                           char** argv);
void print_usage(const char* program_name);
}  // namespace ioting::config