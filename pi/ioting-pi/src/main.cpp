#include "sensor/bme280_sysfs_reader.hpp"

#include <chrono>
#include <csignal>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <thread>

namespace {

volatile std::sig_atomic_t g_running = 1;

void handle_signal(int) {
    g_running = 0;
}

std::string local_now_iso8601() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t now_time = std::chrono::system_clock::to_time_t(now);

    std::tm local_tm{};
    localtime_r(&now_time, &local_tm);

    std::ostringstream oss;
    oss << std::put_time(&local_tm, "%Y-%m-%dT%H:%M:%S%z");
    return oss.str();
}

void print_usage(const char* program_name) {
    std::cerr
        << "Usage: " << program_name << " [--device-path <path>] [--interval-seconds <n>] [--once]\n";
}

}  // namespace

int main(int argc, char** argv) {
    std::string device_path = "/sys/bus/iio/devices/iio:device0";
    int interval_seconds = 5;
    bool once = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--device-path" && i + 1 < argc) {
            device_path = argv[++i];
        } else if (arg == "--interval-seconds" && i + 1 < argc) {
            interval_seconds = std::stoi(argv[++i]);
            if (interval_seconds <= 0) {
                std::cerr << "interval must be > 0\n";
                return 1;
            }
        } else if (arg == "--once") {
            once = true;
        } else {
            print_usage(argv[0]);
            return 1;
        }
    }

    std::signal(SIGINT, handle_signal);
    std::signal(SIGTERM, handle_signal);

    ioting::sensor::Bme280SysfsReader reader(device_path);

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
                      << sample.humidity_percent
                      << "}" << std::endl;

            if (once) {
                break;
            }

            std::this_thread::sleep_for(std::chrono::seconds(interval_seconds));
        } while (g_running == 1);
    } catch (const std::exception& ex) {
        std::cerr << "Sensor read error: " << ex.what() << '\n';
        return 2;
    }

    return 0;
}
