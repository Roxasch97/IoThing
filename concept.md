# IoT Telemetry System: Concept & Architecture

**Project Goal:** Production-grade IoT data pipeline showcasing modern embedded C++, professional software practices, and Linux application development.

**Portfolio Focus:** CI/CD, testing, code quality, scalable architecture, secure communication, and real-world deployment patterns.

**Key Constraint:** C++ Linux application running on Raspberry Pi OS Lite (not bare-metal firmware).

---

## Architecture Overview

```
┌─────────────────────────────────────────────────────────────────┐
│ Raspberry Pi Zero W/W2 (Linux Application Layer)               │
│ ┌──────────────────────────────────────────────────────────┐   │
│ │ Raspberry Pi OS Lite                                     │   │
│ │ ┌──────────────────────────────────────────────────────┐ │   │
│ │ │ C++ Telemetry Daemon (systemd service)              │ │   │
│ │ │ • BME280 driver via /dev/i2c-1 and ioctl            │ │   │
│ │ │ • JSON payload encoding                              │ │   │
│ │ │ • Exponential backoff retry logic                    │ │   │
│ │ │ • Local SQLite buffering for resilience             │ │   │
│ │ │ • spdlog integration with syslog                     │ │   │
│ │ │ • Graceful shutdown handling                         │ │   │
│ │ └──────────────────────────────────────────────────────┘ │   │
│ └──────────────────────────────────────────────────────────┘   │
└──────────────────────────────────────────────────────────────────┘
                              ↓
                    HTTPS with API key auth
                              ↓
┌─────────────────────────────────────────────────────────────────┐
│ VPS (Hetzner)                                                   │
│ ┌──────────────────────────────────────────────────────────┐   │
│ │ Caddy (TLS termination, reverse proxy)                  │   │
│ └──────────────────────────────────────────────────────────┘   │
│                              ↓                                   │
│ ┌──────────────────────────────────────────────────────────┐   │
│ │ Rust Ingestion API                                  │   │
│ │ • Payload validation and sanitization                   │   │
│ │ • Rate limiting and authentication                      │   │
│ │ • Write to InfluxDB                                     │   │
│ │ • Structured logging (tracing)                     │   │
│ └──────────────────────────────────────────────────────────┘   │
│                              ↓                                   │
│ ┌──────────────────────────────────────────────────────────┐   │
│ │ InfluxDB 2.x (Time-series database)                    │   │
│ │ • Automatic retention policies                          │   │
│ │ • Downsampling for long-term trends                     │   │
│ └──────────────────────────────────────────────────────────┘   │
│                              ↓                                   │
│ ┌──────────────────────────────────────────────────────────┐   │
│ │ Grafana (Dashboards & alerting)                        │   │
│ │ • Real-time charts                                      │   │
│ │ • SLA monitoring (data staleness alerts)               │   │
│ │ • Email/webhook alerts                                  │   │
│ └──────────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────────┘
```

---

## Technology Stack Rationale

### **Raspberry Pi Side: Modern C++ on Linux**

**Why C++17 on Linux (not bare-metal):**
- Aligns with your embedded C background and portfolio goals
- Demonstrates professional Linux application development
- Access to mature Linux APIs (syslog, systemd, /dev/i2c-x, etc.)
- Rich ecosystem of well-maintained libraries
- Learn Linux system programming patterns (signals, IPC, process management)

**Key Libraries & Tools:**
- **CMake 3.20+**: Industry-standard build system for C++
- **libcurl**: Mature, battle-tested HTTP client library
- **nlohmann/json**: Header-only JSON library, widely used in production
- **SQLite3**: Lightweight local storage for resilience
- **OpenSSL**: TLS and API key handling
- **spdlog**: Structured logging to syslog
- **Google Test**: Unit testing framework
- **clang-format, clang-tidy, cppcheck**: Code quality and static analysis

**Linux Integration:**
- Direct I2C access via `/dev/i2c-1` (standard Linux interface)
- systemd service file for automatic startup and management
- syslog for centralized logging (queryable via `journalctl`)
- Signal handling for graceful shutdown
- File permissions and user/group ownership best practices

**Code Organization:**
```
ioting-pi/
├── CMakeLists.txt              # Top-level build config
├── conanfile.txt               # Dependency management (Conan 2)
├── src/
│   ├── main.cpp
│   ├── sensor/
│   │   ├── bme280_driver.hpp
│   │   └── bme280_driver.cpp
│   ├── network/
│   │   ├── https_client.hpp
│   │   └── https_client.cpp
│   ├── storage/
│   │   ├── sqlite_buffer.hpp
│   │   └── sqlite_buffer.cpp
│   └── config/
│       ├── config.hpp
│       └── config.cpp
├── tests/
│   ├── CMakeLists.txt
│   ├── sensor_tests.cpp
│   ├── network_tests.cpp
│   └── storage_tests.cpp
├── systemd/
│   └── ioting-agent.service    # systemd unit file
├── .github/workflows/
│   ├── build.yml               # CI pipeline
│   ├── sanitizers.yml          # Memory/UB detection
│   └── coverage.yml            # Code coverage reporting
├── docs/
│   ├── BUILDING.md
│   ├── DEPLOYMENT.md
│   └── API_PROTOCOL.md
└── .clang-format, .clang-tidy  # Code quality configs
```

### **VPS Side: Rust API Server**

**Why Rust:**
- Memory safety without garbage collection (no runtime overhead)
- Excellent async runtime (`tokio`) for handling concurrent requests
- Single binary deployment (no runtime dependencies)
- Type safety and compile-time guarantees prevent entire classes of bugs
- Modern systems language; strong portfolio value
- Perfect learning opportunity alongside embedded C++ work

**Key Libraries:**
- **actix-web** or **axum** for HTTP server (lightweight, fast)
- **tokio** for async runtime
- **serde** + **serde_json** for JSON serialization
- **influxdb2** Rust client for InfluxDB writes
- **tracing** for structured logging
- **tower** for middleware (auth, logging, rate limiting)
- **thiserror** for error handling

**Why actix-web over axum:** Actix is more batteries-included and beginner-friendly; Axum is lower-level but requires more scaffold code.

**Code Organization:**
```
ioting-api/
├── Cargo.toml              # Rust dependencies
├── Cargo.lock              # Locked versions
├── src/
│   ├── main.rs             # Application entry point
│   ├── handlers/
│   │   ├── mod.rs
│   │   ├── telemetry.rs
│   │   └── health.rs
│   ├── models/
│   │   ├── mod.rs
│   │   └── payload.rs
│   ├── storage/
│   │   ├── mod.rs
│   │   └── influx.rs
│   ├── middleware/
│   │   ├── mod.rs
│   │   ├── auth.rs
│   │   └── logging.rs
│   ├── config.rs
│   └── error.rs            # Error types
├── tests/
│   ├── integration_tests.rs
│   └── fixtures/
├── .github/workflows/
│   ├── test.yml
│   └── docker-build.yml
├── Dockerfile
├── .rustfmt.toml           # Code formatting config
└── docs/
    └── API.md
```

**Learning Path (Phase 1):**
- Implement basic HTTP server with actix-web
- Deserialize JSON payloads with serde
- Add error handling with `Result<T, E>` pattern
- Write unit tests (Rust testing is straightforward)
- Deploy as Docker image

**By end of Phase 1, you'll know:**
- Rust ownership and borrowing (hands-on)
- Async/await patterns in practice
- Error handling (Result/Option)
- Testing and CI integration
- Modern web service architecture

### **Database: InfluxDB 2.x**

- Purpose-built for time-series data (temperature, humidity, pressure)
- Automatic downsampling and retention policies
- Native Grafana integration
- Lightweight on resources (suitable for small home deployments)
- Flux query language for complex aggregations

### **Dashboard: Grafana**

- Industry standard for monitoring and observability
- Rich visualization options (heatmaps, stat panels, gauges)
- Alert integration (email, Slack, webhooks)
- Role-based access control

### **Reverse Proxy: Caddy**

- Automatic HTTPS with Let's Encrypt
- Minimal configuration (no certificate management headache)
- Built-in security headers
- Lightweight and reliable

---

## Software Engineering Practices

### **1. Version Control & Branching**

- **Git workflow:** Git Flow (main, develop, feature branches)
- **Commit messages:** Conventional Commits (`feat:`, `fix:`, `refactor:`, `docs:`, etc.)
- **Pull requests:** Required reviews before merge to main

### **2. Testing Strategy**

**Unit Tests (Pi C++ code):**
- Google Test framework
- Mock sensor driver (avoid hardware dependency)
- Test JSON encoding/decoding
- Test retry logic and backoff calculations
- Test SQLite buffer edge cases (full disk, corruption, concurrent access)
- **Target:** 80%+ code coverage

**Integration Tests:**
- Mock HTTP server to test payload transmission
- Test end-to-end sensor → buffer → HTTP pipeline
- Test config loading and validation

**API Tests (VPS):**
- Test valid and invalid payloads
- Test rate limiting enforcement
- Test authentication and authorization
- Test InfluxDB write operations
- Test error responses

### **3. Continuous Integration (GitHub Actions)**

**Pipeline stages:**

1. **Build & Compile**
   - CMake configure for ARM target (cross-compile setup)
   - Build C++ code with strict warnings (`-Wall -Wextra -Wpedantic -Werror`)
   - Build and test Go API service

2. **Static Analysis**
   - `clang-tidy` with strict checks for C++ code
   - `cppcheck` for additional C++ defects
   - `cargo clippy` for Rust code analysis
   - `cargo fmt --check` for formatting
   - SonarQube integration (optional for advanced analysis)

3. **Testing**
   - Run all unit and integration tests
   - Generate code coverage reports
   - Upload to Codecov or Coveralls
   - Fail if coverage decreases

4. **Sanitizers** (on x86 during CI)
   - AddressSanitizer (memory bugs)
   - UndefinedBehaviorSanitizer (undefined behavior)
   - ThreadSanitizer (data races, if applicable)

5. **Code Quality Gates**
   - Must pass all tests
   - Code coverage must not decrease
   - No compiler warnings or clang-tidy violations
   - Code formatting check (clang-format)

6. **Artifacts**
   - Build binaries for Raspberry Pi (armhf or arm64)
   - Docker image for VPS API (Rust, ~50-100 MB)
   - Documentation (Doxygen for C++, rustdoc for Rust)
   - Build logs for debugging

### **4. Code Quality**

- **.clang-format**: Enforce consistent style (Google or LLVM)
- **.clang-tidy**: Catch common C++ mistakes and anti-patterns
- **Compiler flags**: `-Wall -Wextra -Wpedantic -Werror`
- **Documentation**: Doxygen comments for all public APIs
- **Code reviews**: All PRs reviewed for correctness and style

### **5. Logging & Observability**

**Pi side:**
- spdlog for structured logging → syslog
- Log levels: DEBUG, INFO, WARN, ERROR
- Log: sensor reads, network events, retries, errors, startup/shutdown
- Queryable via `journalctl -u ioting-agent`

**VPS side:**
- Structured JSON logging (zap in Go)
- Log: request metrics, validation errors, DB writes, errors
- Centralized log aggregation (optional: ELK stack or Grafana Loki)

---

## Implementation Phases

### **Phase 1: MVP (4–6 weeks)**

**Goal:** End-to-end working system with tests and CI.

1. **Pi C++ skeleton**
   - CMake project with Conan for dependencies
   - BME280 driver (read from /dev/i2c-1)
   - Unit tests for sensor driver (mock I2C)
   - GitHub Actions CI (build + tests pass)

2. **Local logging**
   - spdlog integration to stderr and syslog
   - Write sensor reads to SQLite buffer
   - Verify data integrity and error handling

3. **HTTP client**
   - libcurl with HTTPS + API key auth
   - Encode sensor reads as JSON payloads
   - Fixed retry logic (exponential backoff)
   - Integration tests with mock HTTP server

4. **VPS API** (Rust with actix-web)
   - HTTP endpoint accepting JSON payloads
   - Payload validation and sanitization (serde)
   - Write to InfluxDB via influxdb2 crate
   - Health check endpoint (`/health`)
   - GitHub Actions CI (tests + Docker build)

5. **InfluxDB setup**
   - Docker container or systemd service
   - Single bucket for sensor data (`telemetry`)
   - Retention policy: 90 days raw, auto-downsampled for 1 year

6. **Grafana dashboards**
   - Temperature, humidity, pressure panels
   - 24-hour, 7-day, 30-day time range views
   - Min/max/average stats and trends

7. **Caddy reverse proxy**
   - TLS termination for API and Grafana
   - Basic rate limiting on API endpoints

8. **Deployment**
   - systemd service file for Pi agent
   - Docker Compose for VPS (API, InfluxDB, Grafana, Caddy)
   - Configuration via environment variables

### **Phase 2: Hardening & Observability (2–3 weeks)**

1. **Resilience on Pi**
   - Exponential backoff with jitter
   - Local SQLite buffering for network outages
   - Automatic cleanup of old buffered data
   - systemd auto-restart on crash (`Restart=always`)

2. **Security**
   - API key rotation strategy (versioned keys)
   - HTTPS certificate pinning (optional, advanced)
   - Input validation and sanitization
   - Rate limiting on API (per-key and per-IP)

3. **Monitoring**
   - Grafana alert: data older than 10 minutes
   - Grafana alert: sensor out of plausible range (e.g., temp > 60°C)
   - Caddy access logs and error monitoring
   - API error rate and latency dashboards

4. **Testing coverage**
   - Edge cases: network timeouts, malformed JSON, disk full scenarios
   - Load test the API (expected: ~12 requests/day per Pi device, can scale to hundreds of devices)
   - Chaos testing: simulate network partitions and packet loss

5. **Documentation**
   - Build instructions (Raspberry Pi OS native build and cross-compile)
   - Deployment guide (VPS setup, systemd, Docker Compose)
   - API protocol specification
   - Troubleshooting guide (common issues and solutions)
   - Linux application development patterns used

### **Phase 3: Optional Advanced Features (2+ weeks)**

- **WireGuard tunnel** between Pi and VPS (VPN isolation, phase 2)
- **Multiple sensors** (add more BME280 devices or different sensor types)
- **Data validation & anomaly detection** (reject physical impossibilities)
- **Historical data analysis** (weekly email digest of statistics)
- **Mobile-friendly Grafana views** and responsive dashboards
- **Backup & disaster recovery** (InfluxDB snapshots and restore automation)
- **Metrics collection** (Prometheus metrics from both Pi and API for infrastructure monitoring)
- **Pluggable transport layer** (`ITelemetryTransport` interface with HTTPS implementation first, MQTT optional later)

---

## Deployment Model

### **Local Network (Raspberry Pi)**

- Raspberry Pi OS Lite (latest, 32-bit armhf or 64-bit arm64)
- C++ binary compiled for ARM architecture
- systemd service: `/etc/systemd/system/ioting-agent.service`
- Logs to syslog (queryable via `journalctl -u ioting-agent -f`)
- Configuration: `/etc/ioting/config.json`
- API key: `/etc/ioting/api.key` (read-only, owned by root)

**systemd Service Example:**
```ini
[Unit]
Description=IoT Telemetry Agent
After=network-online.target
Wants=network-online.target

[Service]
Type=simple
ExecStart=/usr/local/bin/ioting-agent
Restart=always
RestartSec=10
StandardOutput=journal
StandardError=journal
SyslogIdentifier=ioting-agent

[Install]
WantedBy=multi-user.target
```

### **VPS (Hetzner)**

- Docker Compose orchestration
  - `api-service` container (Rust binary + Alpine Linux, ~50-100 MB)
  - `influxdb` container (time-series database)
  - `grafana` container (dashboards)
  - `caddy` container (reverse proxy with auto-HTTPS)
- All services exposed through Caddy on ports 80/443
- `compose.yml` with `.env` for secrets (API keys, database passwords)
- Volume mounts for persistent data (InfluxDB, Grafana)

---

## Security & API Protocol

### **Pi → VPS Communication**

**Endpoint:** `POST https://api.yourdomain.com/telemetry`

**Request Headers:**
```
Authorization: Bearer {api-key}
Content-Type: application/json
```

**Payload:**
```json
{
  "device_id": "pi-zero-1",
  "timestamp": "2026-06-16T14:23:45Z",
  "temperature_c": 22.5,
  "humidity_percent": 45.3,
  "pressure_pa": 101325
}
```

**Response (Success):**
```
HTTP 204 No Content
```

**Response (Error):**
```
HTTP 400 Bad Request
{
  "error": "invalid_payload",
  "details": "temperature_c out of range [-50, 85]"
}
```

### **Authentication & Security**

- API key: 32-byte random hex, stored as bcrypt hash on VPS
- Pi: stores key in `/etc/ioting/api.key` (read-only, 0400 permissions)
- VPS: rotates keys periodically; old keys have 7-day transition window
- HTTPS enforced everywhere (Caddy automatic)
- Rate limiting: 100 requests/minute per key

---

## Portfolio Highlights

This project demonstrates:

✅ **Modern C++** (C++17, CMake, Conan package management, best practices)  
✅ **Linux Application Development** (systemd, syslog, I2C /dev interface, process management)  
✅ **Embedded Systems on Linux** (hardware integration, constrained resources, reliability)  
✅ **Modern Rust** (async/await, type safety, error handling, systems programming)  
✅ **Polyglot Architecture** (C++ + Rust, demonstrating language-appropriate choices)  
✅ **Software Testing** (unit tests, integration tests, mocking, 80%+ coverage)  
✅ **CI/CD** (GitHub Actions, automated builds, static analysis, sanitizers, coverage)  
✅ **Cloud Architecture** (API design, database schema, scalability)  
✅ **Security** (HTTPS, API authentication, input validation, key management)  
✅ **Production Practices** (logging, observability, error handling, documentation)  
✅ **Scalability** (design handles multiple Pi devices, proper retention policies)

---

## Next Steps

1. **Repository Setup:** Create `ioting-pi` (C++) and `ioting-api` (Rust) repositories with proper structure
2. **CI/CD Templates:** Write initial GitHub Actions workflows for both repos
3. **CMake & Conan (Pi):** Build system with dependency management
4. **Cargo Project (Rust):** Initialize Rust project with actix-web skeleton
5. **Systemd Integration:** Service file and Linux process management
6. **Phase 1 Execution:** Sensor driver + HTTP client + basic tests
