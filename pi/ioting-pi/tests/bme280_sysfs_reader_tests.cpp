#include "sensor/bme280_sysfs_reader.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>

using ioting::sensor::Bme280SysfsReader;
using ioting::sensor::TelemetrySample;

namespace fs = std::filesystem;

// ── Fixture ───────────────────────────────────────────────────────────────────

// Creates a temporary directory with fake IIO sysfs files for each test.
// The directory and all its contents are removed after each test.
class Bme280SysfsReaderTest : public ::testing::Test {
 protected:
  fs::path device_dir;

  void SetUp() override {
    device_dir = fs::temp_directory_path() / "ioting_test_iio";
    fs::create_directories(device_dir);
  }

  void TearDown() override { fs::remove_all(device_dir); }

  void write_file(const std::string& name, const std::string& content) {
    std::ofstream f(device_dir / name);
    f << content;
  }

  void write_valid_sensor_files() {
    write_file("in_temp_input", "25600.000000000\n");
    write_file("in_pressure_input", "101.163425781\n");
    write_file("in_humidityrelative_input", "52824.218750000\n");
  }
};

// ── Conversion correctness ────────────────────────────────────────────────────

TEST_F(Bme280SysfsReaderTest, TemperatureConversion) {
  write_valid_sensor_files();
  Bme280SysfsReader reader(device_dir.string());
  auto sample = reader.read_sample();
  EXPECT_NEAR(sample.temperature_c, 25.6, 0.001);
}

TEST_F(Bme280SysfsReaderTest, PressureConversion) {
  write_valid_sensor_files();
  Bme280SysfsReader reader(device_dir.string());
  auto sample = reader.read_sample();
  EXPECT_NEAR(sample.pressure_hpa, 1011.63, 0.01);
}

TEST_F(Bme280SysfsReaderTest, HumidityConversion) {
  write_valid_sensor_files();
  Bme280SysfsReader reader(device_dir.string());
  auto sample = reader.read_sample();
  EXPECT_NEAR(sample.humidity_percent, 52.824, 0.001);
}

// ── Error handling ────────────────────────────────────────────────────────────

TEST_F(Bme280SysfsReaderTest, ThrowsOnMissingTemperatureFile) {
  write_file("in_pressure_input", "101.163425781\n");
  write_file("in_humidityrelative_input", "52824.218750000\n");
  // in_temp_input intentionally missing
  Bme280SysfsReader reader(device_dir.string());
  EXPECT_THROW((void)reader.read_sample(), std::runtime_error);
}

TEST_F(Bme280SysfsReaderTest, ThrowsOnMissingPressureFile) {
  write_file("in_temp_input", "25600.000000000\n");
  write_file("in_humidityrelative_input", "52824.218750000\n");
  Bme280SysfsReader reader(device_dir.string());
  EXPECT_THROW((void)reader.read_sample(), std::runtime_error);
}

TEST_F(Bme280SysfsReaderTest, ThrowsOnMissingHumidityFile) {
  write_file("in_temp_input", "25600.000000000\n");
  write_file("in_pressure_input", "101.163425781\n");
  Bme280SysfsReader reader(device_dir.string());
  EXPECT_THROW((void)reader.read_sample(), std::runtime_error);
}

TEST_F(Bme280SysfsReaderTest, ThrowsOnNonNumericTemperature) {
  write_file("in_temp_input", "not_a_number\n");
  write_file("in_pressure_input", "101.163425781\n");
  write_file("in_humidityrelative_input", "52824.218750000\n");
  Bme280SysfsReader reader(device_dir.string());
  EXPECT_THROW((void)reader.read_sample(), std::runtime_error);
}

TEST_F(Bme280SysfsReaderTest, ThrowsOnNonexistentDeviceDirectory) {
  Bme280SysfsReader reader("/nonexistent/path");
  EXPECT_THROW((void)reader.read_sample(), std::runtime_error);
}
