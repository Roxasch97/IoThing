# IoThing Setup and Recovery Guide

This document is the rebuild recipe for the Raspberry Pi agent project.
Use it when you get a fresh WSL install or lose your local environment.

## 1. Host Assumptions

- Host OS: Linux (WSL Ubuntu)
- Repo root: `/home/<user>/IoThing`
- Pi target: Raspberry Pi OS 64-bit (aarch64)
- SSH alias `rox` exists in `~/.ssh/config`

Example SSH config:

```sshconfig
Host rox
    HostName 192.168.0.25
    User rox
    IdentityFile ~/.ssh/id_ed25519
```

## 2. Install System Dependencies (WSL)

```bash
sudo apt update
sudo apt install -y \
  build-essential \
  git \
  pkg-config \
  gcc-aarch64-linux-gnu \
  g++-aarch64-linux-gnu \
  binutils-aarch64-linux-gnu \
  python3.11 \
  python3.11-venv
```

Notes:
- `cmake` from apt is optional here because project uses a newer CMake from Python venv.

## 3. Clone and Enter Project

```bash
git clone <your-repo-url> /home/$USER/IoThing
cd /home/$USER/IoThing/pi/ioting-pi
```

## 4. Recreate Python venv and Install Modern CMake

```bash
/usr/bin/python3.11 -m venv .venv
source .venv/bin/activate
pip install --upgrade pip cmake
cmake --version
```

Expected: CMake 4.x from `.venv/bin/cmake`.

## 5. Build with Presets

### Native debug build

```bash
source .venv/bin/activate
cd /home/$USER/IoThing/pi/ioting-pi
cmake --preset native-debug
cmake --build --preset native-debug -j
```

### Cross-compile for Raspberry Pi (aarch64)

```bash
source .venv/bin/activate
cd /home/$USER/IoThing/pi/ioting-pi
cmake --preset aarch64-release
cmake --build --preset aarch64-release -j
file build-aarch64/ioting-agent
```

Expected `file` output contains `ELF 64-bit ... ARM aarch64`.

## 6. Deploy Binary to Raspberry Pi

```bash
cd /home/$USER/IoThing/pi/ioting-pi
scp build-aarch64/ioting-agent rox:~/ioting-agent
```

Run on Pi:

```bash
ssh rox
chmod +x ~/ioting-agent
~/ioting-agent --once
```

Default sensor path is:
- `/sys/bus/iio/devices/iio:device0`

Override if needed:

```bash
~/ioting-agent --device-path /sys/bus/iio/devices/iio:device0 --once
```

## 7. Raspberry Pi Sensor Driver Prerequisites

Ensure I2C and BME280 kernel driver path are available on Pi.

Quick checks on Pi:

```bash
ls /dev/i2c-*
dmesg | grep -Ei "bme280|bmp280|iio"
ls /sys/bus/iio/devices
for d in /sys/bus/iio/devices/iio:device*; do echo "$d"; cat "$d/name"; done
```

## 8. IntelliSense / clangd Notes

- `CMAKE_EXPORT_COMPILE_COMMANDS` is enabled in CMake.
- `compile_commands.json` is available in build output.
- A symlink exists at project root:
  - `pi/ioting-pi/compile_commands.json -> build/compile_commands.json`

If language features break, rerun configure:

```bash
source .venv/bin/activate
cd /home/$USER/IoThing/pi/ioting-pi
cmake --preset native-debug
```

## 9. Common Recovery Checklist

1. Activate venv: `source .venv/bin/activate`
2. Confirm toolchain: `aarch64-linux-gnu-g++ --version`
3. Confirm CMake version: `cmake --version`
4. Reconfigure presets: `cmake --preset native-debug` and `cmake --preset aarch64-release`
5. Rebuild: `cmake --build --preset aarch64-release -j`
6. Redeploy binary via `scp`

## 10. Current Timestamp Behavior

The agent outputs local time with numeric timezone offset in ISO-8601-like format, for example:

- `2026-06-30T13:58:15+0200`

## 11. Code Formatting

The project uses `clang-format` with Google style.

Install:

```bash
sudo apt install clang-format
```

Style config is committed at `pi/ioting-pi/.clang-format`.

Format all source files in place:

```bash
source .venv/bin/activate
cd /home/$USER/IoThing/pi/ioting-pi
cmake --preset native-debug          # ensure build dir exists
cmake --build --preset native-debug --target format
```

Check formatting without modifying files (used in CI):

```bash
cmake --build --preset native-debug --target format-check
```

`format-check` exits non-zero if any file is not formatted correctly, making it suitable for CI gates.

## 12. Runtime Configuration

Current implemented runtime path:
- BME280 read via Linux IIO sysfs
- JSON payload serialization
- `stdout` transport for local verification
- `http` transport selection is parsed, but the concrete transport is not implemented yet

The agent reads configuration from environment variables (intended for systemd `EnvironmentFile`):

| Variable | Default | Description |
|---|---|---|
| `IOTING_DEVICE_PATH` | `/sys/bus/iio/devices/iio:device0` | IIO sysfs device path |
| `IOTING_INTERVAL_SECONDS` | `5` | Seconds between sensor reads |
| `IOTING_TRANSPORT_TYPE` | `stdout` | Telemetry transport selection (`stdout` or `http`) |

CLI flags override environment variables:

```bash
ioting-agent --device-path /sys/bus/iio/devices/iio:device0 --interval-seconds 10 --transport-type stdout --once
```

Precedence (highest wins): CLI flags > environment variables > compiled defaults.
