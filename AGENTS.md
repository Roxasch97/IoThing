# IoThing Agent Instructions

## Scope and source of truth

- Treat `pi/ioting-pi` as the active implementation surface for this repository.
- Use actual code and [docs/SETUP.md](docs/SETUP.md) as the source of truth for current behavior.
- Treat [concept.md](concept.md) as product direction and desired architecture; do not assume every item there is implemented.

## Working area

- Main entry point: `pi/ioting-pi/src/main.cpp`
- Current module split: `src/config`, `src/sensor`, `src/transport`
- Unit tests live in `pi/ioting-pi/tests`
- Hardware access currently goes through Linux IIO sysfs, not direct I2C ioctl access

## Build and validation

- Run CMake commands from `pi/ioting-pi`.
- Before builds, activate the local venv when present: `source .venv/bin/activate`
- Preferred local configure/build flow:
  - `cmake --preset native-debug`
  - `cmake --build --preset native-debug -j`
- Preferred test flow:
  - `ctest --preset native-test`
- Preferred formatting checks:
  - `cmake --build --preset native-debug --target format-check`
  - `cmake --build --preset native-debug --target format`
- Cross-compile flow for Raspberry Pi:
  - `cmake --preset aarch64-release`
  - `cmake --build --preset aarch64-release -j`
- Cross-compiling skips tests by design. If behavior changes, validate natively first whenever possible.

## C++ expectations

- Stay within C++17 and preserve the existing simple CMake structure unless the task requires broader change.
- Prefer small, testable abstractions over speculative architecture.
- Preserve or improve clear ownership, RAII, const-correctness, and error handling.
- Keep hardware-facing code isolated so logic remains host-testable.
- Match the repository's current error style: configuration and sensor failures surface as exceptions and are handled near the program boundary.

## Teaching mode

- The user expects the agent to act as a guide for C++ and industry-grade practices, not only to deliver edits.
- When changing C++ code, explain the reasoning briefly in terms of ownership, lifetime, interfaces, error handling, testability, or build impact.
- When a design choice is non-obvious, prefer showing the tradeoff in the context of this codebase over giving generic C++ advice.
- When the user asks for a recap or explanation, anchor it to concrete files and the current implementation rather than abstract textbook examples.

## Project-specific pitfalls

- Confirm configuration precedence in code paths, not just in docs. Runtime config is intended to be defaults < environment < CLI.
- Check initialization order carefully when config influences object construction. In the current implementation, transport selection should be validated against when config is applied.
- Do not assume cross-build artifacts prove runtime behavior on the Pi; host tests and Pi deployment checks cover different risks.

## Documentation links

- Setup, toolchain, deployment, and formatting workflow: [docs/SETUP.md](docs/SETUP.md)
- High-level project direction and aspirational architecture: [concept.md](concept.md)