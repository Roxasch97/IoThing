#pragma once
#include <string>

namespace ioting::transport {
class ITelemetryTransport {
 public:
  virtual ~ITelemetryTransport() = default;
  virtual void send(const std::string& payload) = 0;
};
}  // namespace ioting::transport