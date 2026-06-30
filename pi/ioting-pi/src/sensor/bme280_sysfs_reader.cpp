#include "sensor/bme280_sysfs_reader.hpp"

#include <fstream>
#include <stdexcept>

namespace ioting::sensor {

Bme280SysfsReader::Bme280SysfsReader(std::string device_path)
    : device_path_(std::move(device_path)) {}

double Bme280SysfsReader::read_double_file(const std::string& file_name) const {
    const std::string full_path = device_path_ + "/" + file_name;
    std::ifstream input(full_path);

    if (!input.is_open()) {
        throw std::runtime_error("Failed to open sensor file: " + full_path);
    }

    double value = 0.0;
    input >> value;

    if (input.fail()) {
        throw std::runtime_error("Failed to parse numeric value from: " + full_path);
    }

    return value;
}

TelemetrySample Bme280SysfsReader::read_sample() const {
    const double temp_input = read_double_file("in_temp_input");
    const double pressure_input = read_double_file("in_pressure_input");
    const double humidity_input = read_double_file("in_humidityrelative_input");

    TelemetrySample sample{};

    // Kernel exports temp in milli-degC and humidity in milli-%RH.
    sample.temperature_c = temp_input / 1000.0;
    sample.humidity_percent = humidity_input / 1000.0;

    // Kernel exports pressure in kPa; convert to hPa for common weather tooling.
    sample.pressure_hpa = pressure_input * 10.0;

    return sample;
}

}  // namespace ioting::sensor
