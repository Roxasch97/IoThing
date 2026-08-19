#pragma once
#include <string>

#include "sensor/bme280_sysfs_reader.hpp"

namespace ioting::transport {
[[nodiscard]] std::string serialize_sample(
    const ioting::sensor::TelemetrySample& sample,
    const std::string& timestamp);

}  // namespace ioting::transport