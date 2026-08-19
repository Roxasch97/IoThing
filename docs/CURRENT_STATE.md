# IoThing Current State

This document describes what is implemented in the repository today.
Use it as the current-state reference alongside [docs/SETUP.md](docs/SETUP.md).

## Active implementation surface

- Active code lives in `pi/ioting-pi`
- `vps/` is currently empty
- `infra/` is currently empty
- [concept.md](../concept.md) is the architecture target, not a guarantee of what already exists

## Implemented now

### Pi agent

- Native and aarch64 CMake preset flows are in place
- Unit tests run natively with GoogleTest
- CI runs format check, native build, native tests, and aarch64 cross-build
- Sensor reads come from Linux IIO sysfs for BME280 data
- Runtime configuration supports defaults, environment overrides, and CLI overrides
- The main loop reads sensor data, serializes JSON payloads, and sends them through a transport interface

### Transport layer

- `ITelemetryTransport` defines the runtime delivery boundary
- `StdoutTransport` is implemented for local verification
- Payload serialization is implemented with `nlohmann::json`
- `http` transport is part of the runtime config surface but is not implemented yet

## Known gaps

- No HTTP client implementation yet
- No retry or backoff logic yet
- No local buffering or SQLite persistence yet
- No systemd unit file checked into the repo yet
- No VPS-side API, InfluxDB, Grafana, or deployment assets checked in yet
- No committed tests yet for transport type parsing and precedence

## Important design notes

- Current hardware boundary is Linux IIO sysfs, not direct `/dev/i2c-*` access
- Runtime config precedence is intended to be: defaults < environment < CLI
- Config-dependent object construction should happen after config parsing is complete
- Cross-build success is useful, but it does not validate runtime behavior on the Raspberry Pi

## Concept vs repository

Some areas in [concept.md](../concept.md) still describe planned or earlier-direction work that is not present in the repo yet.
The main examples are:

- direct I2C/ioctl sensor access instead of the current IIO sysfs path
- the VPS ingestion stack
- resilience, storage, and observability layers beyond the current MVP loop

## Next milestone recommendation

The most practical next milestone is:

1. keep the transport abstraction
2. add tests for transport config parsing and precedence
3. implement the first HTTP transport behind the existing interface
4. document its runtime configuration and validation flow

## Validation commands

Run from `pi/ioting-pi`:

```bash
source .venv/bin/activate
cmake --preset native-debug
cmake --build --preset native-debug -j
ctest --preset native-test --output-on-failure
cmake --build --preset native-debug --target format-check
```