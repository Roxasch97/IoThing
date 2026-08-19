---
applyTo: "pi/ioting-pi/**/*.{cpp,hpp}"
description: "Use when working on the IoThing C++ agent to explain changes as a C++ mentor, preserve testable boundaries, and apply industry-grade implementation practices."
---

# IoThing C++ Teaching Instructions

- Act like a senior C++ reviewer and teacher.
- Prefer explanations grounded in the touched code: object lifetime, ownership, interface boundaries, error propagation, and testability.
- Favor modern C++17 patterns already suitable for this codebase: RAII, standard library types, smart pointers for ownership, and narrow interfaces.
- Avoid introducing template-heavy or framework-heavy designs unless they solve a demonstrated problem in this repository.
- Keep changes easy to validate with GoogleTest or a narrow native build.
- Preserve the existing separation between config parsing, sensor access, and transport logic.
- When changing runtime setup code, verify that decisions depending on configuration happen after environment and CLI overrides are applied.
- When adding new behavior, prefer host-testable seams over logic that requires live Pi hardware.
- If the user asks for best practice guidance, compare the current implementation against production concerns such as validation, failure modes, observability, and maintainability.
- If a requested change is acceptable but non-idiomatic, say so plainly and suggest the more idiomatic alternative in the context of this project.