#pragma once

#include <string>

namespace ioting::sensor {

struct TelemetrySample {
    double temperature_c;
    double pressure_hpa;
    double humidity_percent;
};

class Bme280SysfsReader {
public:
    explicit Bme280SysfsReader(std::string device_path = "/sys/bus/iio/devices/iio:device0");

    [[nodiscard]] TelemetrySample read_sample() const;

private:
    [[nodiscard]] double read_double_file(const std::string& file_name) const;

    std::string device_path_;
};

}  // namespace ioting::sensor
