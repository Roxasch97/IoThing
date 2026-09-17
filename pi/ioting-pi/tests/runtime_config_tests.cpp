#include "config/runtime_config.hpp"

#include <gtest/gtest.h>

#include <cstdlib>

using ioting::config::RuntimeConfig;
using ioting::config::TransportType;
using ioting::config::apply_cli_args;
using ioting::config::apply_environment;

// ── Helpers ──────────────────────────────────────────────────────────────────

// Builds a fake argc/argv from an initializer list of string literals.
// Keeps string storage alive for the duration of the test.
struct ArgList {
  std::vector<std::string> storage;
  std::vector<char*> ptrs;

  ArgList(std::initializer_list<const char*> args) {
    for (auto a : args) storage.emplace_back(a);
    for (auto& s : storage) ptrs.push_back(s.data());
  }

  int argc() { return static_cast<int>(ptrs.size()); }
  char** argv() { return ptrs.data(); }
};

// RAII wrapper: sets an env var on construction, unsets on destruction.
struct ScopedEnv {
  std::string key;
  ScopedEnv(const char* k, const char* v) : key(k) { setenv(k, v, 1); }
  ~ScopedEnv() { unsetenv(key.c_str()); }
};

// ── Default construction ──────────────────────────────────────────────────────

TEST(RuntimeConfigDefaults, DevicePath) {
  RuntimeConfig cfg{};
  EXPECT_EQ(cfg.device_path, "/sys/bus/iio/devices/iio:device0");
}

TEST(RuntimeConfigDefaults, IntervalSeconds) {
  RuntimeConfig cfg{};
  EXPECT_EQ(cfg.interval_seconds, 5);
}

TEST(RuntimeConfigDefaults, OnceIsFalse) {
  RuntimeConfig cfg{};
  EXPECT_FALSE(cfg.once);
}

// ── apply_environment ─────────────────────────────────────────────────────────

TEST(ApplyEnvironment, OverridesDevicePath) {
  ScopedEnv env("IOTING_DEVICE_PATH", "/test/device");
  auto cfg = apply_environment(RuntimeConfig{});
  EXPECT_EQ(cfg.device_path, "/test/device");
}

TEST(ApplyEnvironment, IgnoresEmptyDevicePath) {
  ScopedEnv env("IOTING_DEVICE_PATH", "");
  auto cfg = apply_environment(RuntimeConfig{});
  EXPECT_EQ(cfg.device_path, "/sys/bus/iio/devices/iio:device0");
}

TEST(ApplyEnvironment, OverridesIntervalSeconds) {
  ScopedEnv env("IOTING_INTERVAL_SECONDS", "30");
  auto cfg = apply_environment(RuntimeConfig{});
  EXPECT_EQ(cfg.interval_seconds, 30);
}

TEST(ApplyEnvironment, ThrowsOnZeroInterval) {
  ScopedEnv env("IOTING_INTERVAL_SECONDS", "0");
  EXPECT_THROW(apply_environment(RuntimeConfig{}), std::runtime_error);
}

TEST(ApplyEnvironment, ThrowsOnNegativeInterval) {
  ScopedEnv env("IOTING_INTERVAL_SECONDS", "-5");
  EXPECT_THROW(apply_environment(RuntimeConfig{}), std::runtime_error);
}

TEST(ApplyEnvironment, ThrowsOnNonIntegerInterval) {
  ScopedEnv env("IOTING_INTERVAL_SECONDS", "abc");
  EXPECT_THROW(apply_environment(RuntimeConfig{}), std::runtime_error);
}

TEST(ApplyEnvironment, SetsTransportTypeStdout) {
  ScopedEnv env("IOTING_TRANSPORT_TYPE", "stdout");
  auto cfg = apply_environment(RuntimeConfig{});
  EXPECT_EQ(cfg.transport_type, TransportType::stdout_transport);
}

TEST(ApplyEnvironment, SetsTransportTypeHttp) {
  ScopedEnv env("IOTING_TRANSPORT_TYPE", "http");
  auto cfg = apply_environment(RuntimeConfig{});
  EXPECT_EQ(cfg.transport_type, TransportType::http);
}

TEST(ApplyEnvironment, ThrowsOnInvalidTransportType) {
  ScopedEnv env("IOTING_TRANSPORT_TYPE", "mqtt");
  EXPECT_THROW(apply_environment(RuntimeConfig{}), std::runtime_error);
}

// ── apply_cli_args ────────────────────────────────────────────────────────────

TEST(ApplyCliArgs, OverridesDevicePath) {
  ArgList args{"ioting-agent", "--device-path", "/cli/device"};
  auto cfg = apply_cli_args(RuntimeConfig{}, args.argc(), args.argv());
  EXPECT_EQ(cfg.device_path, "/cli/device");
}

TEST(ApplyCliArgs, OverridesIntervalSeconds) {
  ArgList args{"ioting-agent", "--interval-seconds", "60"};
  auto cfg = apply_cli_args(RuntimeConfig{}, args.argc(), args.argv());
  EXPECT_EQ(cfg.interval_seconds, 60);
}

TEST(ApplyCliArgs, SetsOnceFlag) {
  ArgList args{"ioting-agent", "--once"};
  auto cfg = apply_cli_args(RuntimeConfig{}, args.argc(), args.argv());
  EXPECT_TRUE(cfg.once);
}

TEST(ApplyCliArgs, SetsTransportTypeStdout) {
  ArgList args{"ioting-agent", "--transport-type", "stdout"};
  auto cfg = apply_cli_args(RuntimeConfig{}, args.argc(), args.argv());
  EXPECT_EQ(cfg.transport_type, TransportType::stdout_transport);
}

TEST(ApplyCliArgs, SetsTransportTypeHttp) {
  ArgList args{"ioting-agent", "--transport-type", "http"};
  auto cfg = apply_cli_args(RuntimeConfig{}, args.argc(), args.argv());
  EXPECT_EQ(cfg.transport_type, TransportType::http);
}

TEST(ApplyCliArgs, ThrowsOnInvalidTransportType) {
  ArgList args{"ioting-agent", "--transport-type", "mqtt"};
  EXPECT_THROW(apply_cli_args(RuntimeConfig{}, args.argc(), args.argv()),
               std::runtime_error);
}

TEST(ApplyCliArgs, ThrowsOnZeroInterval) {
  ArgList args{"ioting-agent", "--interval-seconds", "0"};
  EXPECT_THROW(apply_cli_args(RuntimeConfig{}, args.argc(), args.argv()),
               std::runtime_error);
}

TEST(ApplyCliArgs, ThrowsOnNegativeInterval) {
  ArgList args{"ioting-agent", "--interval-seconds", "-1"};
  EXPECT_THROW(apply_cli_args(RuntimeConfig{}, args.argc(), args.argv()),
               std::runtime_error);
}

TEST(ApplyCliArgs, ThrowsOnMissingDevicePathValue) {
  ArgList args{"ioting-agent", "--device-path"};
  EXPECT_THROW(apply_cli_args(RuntimeConfig{}, args.argc(), args.argv()),
               std::runtime_error);
}

TEST(ApplyCliArgs, ThrowsOnUnknownArgument) {
  ArgList args{"ioting-agent", "--unknown"};
  EXPECT_THROW(apply_cli_args(RuntimeConfig{}, args.argc(), args.argv()),
               std::runtime_error);
}

TEST(ApplyCliArgs, CliOverridesEnvironment) {
  ScopedEnv env("IOTING_INTERVAL_SECONDS", "10");
  auto cfg = apply_environment(RuntimeConfig{});
  ArgList args{"ioting-agent", "--interval-seconds", "99"};
  cfg = apply_cli_args(cfg, args.argc(), args.argv());
  EXPECT_EQ(cfg.interval_seconds, 99);
}

TEST(ApplyCliArgs, TransportTypeCliOverridesEnvironment) {
  ScopedEnv env("IOTING_TRANSPORT_TYPE", "stdout");
  auto cfg = apply_environment(RuntimeConfig{});
  ArgList args{"ioting-agent", "--transport-type", "http"};
  cfg = apply_cli_args(cfg, args.argc(), args.argv());
  EXPECT_EQ(cfg.transport_type, TransportType::http);
}
