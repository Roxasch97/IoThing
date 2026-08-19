#include <chrono>
#include <csignal>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

#include "config/runtime_config.hpp"
#include "sensor/bme280_sysfs_reader.hpp"
#include "transport/payload_serializer.hpp"
#include "transport/stdout_transport.hpp"

namespace {

volatile std::sig_atomic_t g_running = 1;

void handle_signal(int) { g_running = 0; }

std::string local_now_iso8601() {
  const auto now = std::chrono::system_clock::now();
  const std::time_t now_time = std::chrono::system_clock::to_time_t(now);

  std::tm local_tm{};
  localtime_r(&now_time, &local_tm);

  std::ostringstream oss;
  oss << std::put_time(&local_tm, "%Y-%m-%dT%H:%M:%S%z");
  return oss.str();
}
}  // namespace

int main(int argc, char** argv) {
  ioting::config::RuntimeConfig cfg{};

  try {
    cfg = ioting::config::apply_environment(cfg);
    cfg = ioting::config::apply_cli_args(cfg, argc, argv);
  } catch (const std::exception& ex) {
    std::cerr << "Configuration error: " << ex.what() << '\n';
    return 1;
  }

  std::unique_ptr<ioting::transport::ITelemetryTransport> transport;
  try {
    switch (cfg.transport_type) {
      case ioting::config::TransportType::stdout_transport:
        transport = std::make_unique<ioting::transport::StdoutTransport>();
        break;
      case ioting::config::TransportType::http:
        throw std::runtime_error("HTTP transport not implemented yet");
    }
  } catch (const std::exception& ex) {
    std::cerr << "Transport initialization error: " << ex.what() << '\n';
    return 1;
  }

  std::signal(SIGINT, handle_signal);
  std::signal(SIGTERM, handle_signal);

  ioting::sensor::Bme280SysfsReader reader(cfg.device_path);

  try {
    do {
      const auto sample = reader.read_sample();
      const auto payload =
          ioting::transport::serialize_sample(sample, local_now_iso8601());

      transport->send(payload);

      if (cfg.once) {
        break;
      }

      std::this_thread::sleep_for(std::chrono::seconds(cfg.interval_seconds));
    } while (g_running == 1);
  } catch (const std::exception& ex) {
    std::cerr << "Sensor read error: " << ex.what() << '\n';
    return 2;
  }

  return 0;
}
