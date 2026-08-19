#include "stdout_transport.hpp"

#include <iostream>

namespace ioting::transport {
void StdoutTransport::send(const std::string& payload) {
  std::cout << payload << std::endl;
}
}  // namespace ioting::transport