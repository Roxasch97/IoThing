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

  std::signal(SIGINT, handle_signal);
  std::signal(SIGTERM, handle_signal);

  ioting::sensor::Bme280SysfsReader reader(cfg.device_path);

  try {
    do {
      const auto sample = reader.read_sample();

      std::cout << "{"
                << "\"timestamp\":\"" << local_now_iso8601() << "\","
                << "\"temperature_c\":" << std::fixed << std::setprecision(2)
                << sample.temperature_c << ","
                << "\"pressure_hpa\":" << std::fixed << std::setprecision(2)
                << sample.pressure_hpa << ","
                << "\"humidity_percent\":" << std::fixed << std::setprecision(2)
                << sample.humidity_percent << "}" << std::endl;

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
