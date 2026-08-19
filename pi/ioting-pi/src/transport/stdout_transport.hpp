#pragma once
#include <string>

#include "transport.hpp"

namespace ioting::transport {
class StdoutTransport : public ITelemetryTransport {
 public:
  void send(const std::string& payload) override;
};
}  // namespace ioting::transport