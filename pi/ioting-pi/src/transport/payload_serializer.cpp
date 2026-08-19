#include "payload_serializer.hpp"

#include <nlohmann/json.hpp>

namespace ioting::transport {
std::string serialize_sample(const ioting::sensor::TelemetrySample& sample,
                             const std::string& timestamp) {
  nlohmann::json j;
  j["timestamp"] = timestamp;
  j["temperature_c"] = sample.temperature_c;
  j["pressure_hpa"] = sample.pressure_hpa;
  j["humidity_percent"] = sample.humidity_percent;

  return j.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
}

}  // namespace ioting::transport