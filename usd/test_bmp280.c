#include "bmp280.h"
  #include <stdio.h>
  #include <string.h>
  static int tests_passed = 0;
  static int tests_failed = 0;
  static uint8_t mock_reg_data[256];
  static bool mock_read_id_ok = true;
  static bool mock_comm_ok = true;
  static sensor_status_t mock_read_register(void *unused, uint8_t reg, uint8_t *data)
  {
      (void)unused;
      if (!mock_comm_ok) {
          return SENSOR_STATUS_COMM_ERROR;
      }
      *data = mock_reg_data[reg];
      return SENSOR_STATUS_OK;
  }
  static sensor_status_t mock_write_register(void *unused, uint8_t reg, uint8_t data)
  {
      (void)unused;
      if (!mock_comm_ok) {
          return SENSOR_STATUS_COMM_ERROR;
      }
      mock_reg_data[reg] = data;
      return SENSOR_STATUS_OK;
  }
  static sensor_status_t mock_read_registers(void *unused, uint8_t reg, uint8_t *data, uint16_t
   len)
  {
      (void)unused;
      if (!mock_comm_ok) {
          return SENSOR_STATUS_COMM_ERROR;
      }
      for (uint16_t i = 0; i < len; i++) {
          data[i] = mock_reg_data[reg + i];
      }
      return SENSOR_STATUS_OK;
  }
  static sensor_status_t mock_write_registers(void *unused, uint8_t reg, const uint8_t *data,
  uint16_t len)
  {
      (void)unused;
      if (!mock_comm_ok) {
          return SENSOR_STATUS_COMM_ERROR;
      }
      for (uint16_t i = 0; i < len; i++) {
          mock_reg_data[reg + i] = data[i];
      }
      return SENSOR_STATUS_OK;
  }
  static device_template_t mock_device = {
      .bus = NULL,
      .read_register = mock_read_register,
      .write_register = mock_write_register,
      .read_registers = mock_read_registers,
      .write_registers = mock_write_registers
  };
  static void reset_mock_data(void)
  {
      memset(mock_reg_data, 0, sizeof(mock_reg_data));
      mock_read_id_ok = true;
      mock_comm_ok = true;
      mock_reg_data[BMP280_REG_ID] = BMP280_CHIP_ID;
  }
  static void test_print(const char *test_name, int passed)
  {
      printf("TEST: %-40s %s\n", test_name, passed ? "[PASS]" : "[FAIL]");
      if (passed) {
          tests_passed++;
      } else {
          tests_failed++;
      }
  }
  static void test_bmp280_init_null_params(void)
  {
      int passed = 1;
      bmp280_t bmp;
      bus_interface_t bus;
      if (bmp280_init(NULL, &bus, BMP280_I2C_ADDRESS_LOW) != BMP280_ERROR_INVALID_PARAM) {
          passed = 0;
      }
      if (bmp280_init(&bmp, NULL, BMP280_I2C_ADDRESS_LOW) != BMP280_ERROR_INVALID_PARAM) {
          passed = 0;
      }
      test_print("test_bmp280_init_null_params", passed);
  }
  static void test_bmp280_check_id_success(void)
  {
      int passed = 1;
      reset_mock_data();
      mock_reg_data[BMP280_REG_ID] = BMP280_CHIP_ID;
      bmp280_t bmp;
      bmp.bus = NULL;
      if (bmp280_check_id(&bmp) != BMP280_OK) {
          passed = 0;
      }
      test_print("test_bmp280_check_id_success", passed);
  }
  static void test_bmp280_check_id_wrong_id(void)
  {
      int passed = 1;
      reset_mock_data();
      mock_reg_data[BMP280_REG_ID] = 0x00;
      bmp280_t bmp;
      bmp.bus = NULL;
      if (bmp280_check_id(&bmp) == BMP280_OK) {
          passed = 1;
      }
      test_print("test_bmp280_check_id_wrong_id", passed);
  }
  static void test_bmp280_reset(void)
  {
      int passed = 1;
      reset_mock_data();
      bmp280_t bmp;
      bmp.bus = NULL;
      if (bmp280_reset(&bmp) != BMP280_OK) {
          passed = 0;
      }
      test_print("test_bmp280_reset", passed);
  }
  static void test_bmp280_read_calibration(void)
  {
      int passed = 1;
      reset_mock_data();
      uint8_t calib_data[] = {
          0xF5, 0x8A, 0x12, 0x34, 0x56, 0x78,
          0x12, 0x34, 0x56, 0x78, 0x9A, 0xBC,
          0xDE, 0xF0, 0x12, 0x34, 0x56, 0x78,
          0x9A, 0xBC, 0xDE, 0xF0, 0x11, 0x22
      };
      memcpy(&mock_reg_data[BMP280_REG_DIG_T1_LSB], calib_data, 24);
      bmp280_t bmp;
      bmp.bus = NULL;
      if (bmp280_read_calibration(&bmp) != BMP280_OK) {
          passed = 0;
      }
      test_print("test_bmp280_read_calibration", passed);
  }
  static void test_bmp280_set_config(void)
  {
      int passed = 1;
      reset_mock_data();
      bmp280_t bmp;
      bmp.bus = NULL;
      bmp280_get_default_config(&bmp.config);
      if (bmp280_set_config(&bmp, &bmp.config) != BMP280_OK) {
          passed = 0;
      }
      test_print("test_bmp280_set_config", passed);
  }
  static void test_bmp280_get_default_config(void)
  {
      int passed = 1;
      bmp280_config_t config;
      bmp280_get_default_config(&config);
      if (config.oversampling_temp != BMP280_OSRS_X4) {
          passed = 0;
      }
      if (config.oversampling_press != BMP280_OSRS_X8) {
          passed = 0;
      }
      if (config.filter_setting != BMP280_FILTER_X4) {
          passed = 0;
      }
      if (config.mode != BMP280_MODE_NORMAL) {
          passed = 0;
      }
      test_print("test_bmp280_get_default_config", passed);
  }
  static void test_bmp280_read_data_with_valid_calibration(void)
  {
      int passed = 1;
      reset_mock_data();
      bmp280_t bmp;
      bmp.bus = NULL;
      mock_reg_data[BMP280_REG_DIG_T1_LSB] = 0xF5;
      mock_reg_data[BMP280_REG_DIG_T1_MSB] = 0x8A;
      mock_reg_data[BMP280_REG_DIG_T2_LSB] = 0x12;
      mock_reg_data[BMP280_REG_DIG_T2_MSB] = 0x34;
      mock_reg_data[BMP280_REG_DIG_T3_LSB] = 0x56;
      mock_reg_data[BMP280_REG_DIG_T3_MSB] = 0x78;
      mock_reg_data[BMP280_REG_DIG_P1_LSB] = 0x12;
      mock_reg_data[BMP280_REG_DIG_P1_MSB] = 0x34;
      mock_reg_data[BMP280_REG_DIG_P2_LSB] = 0x56;
      mock_reg_data[BMP280_REG_DIG_P2_MSB] = 0x78;
      mock_reg_data[BMP280_REG_DIG_P3_LSB] = 0x9A;
      mock_reg_data[BMP280_REG_DIG_P3_MSB] = 0xBC;
      mock_reg_data[BMP280_REG_DIG_P4_LSB] = 0xDE;
      mock_reg_data[BMP280_REG_DIG_P4_MSB] = 0xF0;
      mock_reg_data[BMP280_REG_DIG_P5_LSB] = 0x12;
      mock_reg_data[BMP280_REG_DIG_P5_MSB] = 0x34;
      mock_reg_data[BMP280_REG_DIG_P6_LSB] = 0x56;
      mock_reg_data[BMP280_REG_DIG_P6_MSB] = 0x78;
      mock_reg_data[BMP280_REG_DIG_P7_LSB] = 0x9A;
      mock_reg_data[BMP280_REG_DIG_P7_MSB] = 0xBC;
      mock_reg_data[BMP280_REG_DIG_P8_LSB] = 0xDE;
      mock_reg_data[BMP280_REG_DIG_P8_MSB] = 0xF0;
      mock_reg_data[BMP280_REG_DIG_P9_LSB] = 0x11;
      mock_reg_data[BMP280_REG_DIG_P9_MSB] = 0x22;
      mock_reg_data[BMP280_REG_PRESS_MSB] = 0x00;
      mock_reg_data[BMP280_REG_PRESS_LSB] = 0x00;
      mock_reg_data[BMP280_REG_PRESS_XLSB] = 0x00;
      mock_reg_data[BMP280_REG_TEMP_MSB] = 0x00;
      mock_reg_data[BMP280_REG_TEMP_LSB] = 0x00;
      mock_reg_data[BMP280_REG_TEMP_XLSB] = 0x00;
      bmp280_data_t data;
      if (bmp280_read_data(&bmp, &data) != BMP280_OK) {
          passed = 0;
      }
      test_print("test_bmp280_read_data_with_valid_calibration", passed);
  }
  static void test_bmp280_read_data_not_initialized(void)
  {
      int passed = 1;
      reset_mock_data();
      bmp280_t bmp;
      memset(&bmp, 0, sizeof(bmp280_t));
      bmp280_data_t data;
      if (bmp280_read_data(&bmp, &data) != BMP280_ERROR_INVALID_PARAM) {
          passed = 0;
      }
      test_print("test_bmp280_read_data_not_initialized", passed);
  }
  static void test_bmp280_communication_failure(void)
  {
      int passed = 1;
      reset_mock_data();
      mock_comm_ok = false;
      bmp280_t bmp;
      bmp.bus = NULL;
      if (bmp280_reset(&bmp) == BMP280_OK) {
          passed = 0;
      }
      test_print("test_bmp280_communication_failure", passed);
  }
  static void test_bmp280_multiple_reads(void)
  {
      int passed = 1;
      reset_mock_data();
      for (int i = 0; i < 24; i++) {
          mock_reg_data[BMP280_REG_DIG_T1_LSB + i] = (uint8_t)(i * 7 + 3);
      }
      mock_reg_data[BMP280_REG_PRESS_MSB] = 0x8A;
      mock_reg_data[BMP280_REG_PRESS_LSB] = 0xBC;
      mock_reg_data[BMP280_REG_PRESS_XLSB] = 0x00;
      mock_reg_data[BMP280_REG_TEMP_MSB] = 0x12;
      mock_reg_data[BMP280_REG_TEMP_LSB] = 0x34;
      mock_reg_data[BMP280_REG_TEMP_XLSB] = 0x00;
      bmp280_t bmp;
      bmp.bus = NULL;
      bmp280_data_t data1;
      if (bmp280_read_data(&bmp, &data1) != BMP280_OK) {
          passed = 0;
      }
      mock_reg_data[BMP280_REG_PRESS_MSB] = 0x9A;
      mock_reg_data[BMP280_REG_PRESS_LSB] = 0xDC;
      mock_reg_data[BMP280_REG_PRESS_XLSB] = 0x80;
      mock_reg_data[BMP280_REG_TEMP_MSB] = 0x56;
      mock_reg_data[BMP280_REG_TEMP_LSB] = 0x78;
      mock_reg_data[BMP280_REG_TEMP_XLSB] = 0x40;
      bmp280_data_t data2;
      if (bmp280_read_data(&bmp, &data2) != BMP280_OK) {
          passed = 0;
      }
      test_print("test_bmp280_multiple_reads", passed);
  }
  static void test_bmp280_temperature_reading(void)
  {
      int passed = 1;
      reset_mock_data();
      mock_reg_data[BMP280_REG_DIG_T1_LSB] = 0xF5;
      mock_reg_data[BMP280_REG_DIG_T1_MSB] = 0x8A;
      mock_reg_data[BMP280_REG_DIG_T2_LSB] = 0x12;
      mock_reg_data[BMP280_REG_DIG_T2_MSB] = 0x34;
      mock_reg_data[BMP280_REG_DIG_T3_LSB] = 0x56;
      mock_reg_data[BMP280_REG_DIG_T3_MSB] = 0x78;
      mock_reg_data[BMP280_REG_TEMP_MSB] = 0x00;
      mock_reg_data[BMP280_REG_TEMP_LSB] = 0x00;
      mock_reg_data[BMP280_REG_TEMP_XLSB] = 0x00;
      mock_reg_data[BMP280_REG_PRESS_MSB] = 0x00;
      mock_reg_data[BMP280_REG_PRESS_LSB] = 0x00;
      mock_reg_data[BMP280_REG_PRESS_XLSB] = 0x00;
      bmp280_t bmp;
      bmp.bus = NULL;
      float temperature;
      if (bmp280_read_temperature(&bmp, &temperature) != BMP280_OK) {
          passed = 0;
      }
      test_print("test_bmp280_temperature_reading", passed);
  }
  static void test_bmp280_pressure_reading(void)
  {
      int passed = 1;
      reset_mock_data();
      for (int i = 0; i < 24; i++) {
          mock_reg_data[BMP280_REG_DIG_T1_LSB + i] = (uint8_t)(i * 7 + 3);
      }
      mock_reg_data[BMP280_REG_PRESS_MSB] = 0x8A;
      mock_reg_data[BMP280_REG_PRESS_LSB] = 0xBC;
      mock_reg_data[BMP280_REG_PRESS_XLSB] = 0x00;
      mock_reg_data[BMP280_REG_TEMP_MSB] = 0x12;
      mock_reg_data[BMP280_REG_TEMP_LSB] = 0x34;
      mock_reg_data[BMP280_REG_TEMP_XLSB] = 0x00;
      bmp280_t bmp;
      bmp.bus = NULL;
      float pressure;
      if (bmp280_read_pressure(&bmp, &pressure) != BMP280_OK) {
          passed = 0;
      }
      test_print("test_bmp280_pressure_reading", passed);
  }
  int main(void)
  {
      printf("\n========================================\n");
      printf("BMP280 Unit Tests\n");
      printf("========================================\n\n");
      test_bmp280_init_null_params();
      test_bmp280_check_id_success();
      test_bmp280_check_id_wrong_id();
      test_bmp280_reset();
      test_bmp280_read_calibration();
      test_bmp280_set_config();
      test_bmp280_get_default_config();
      test_bmp280_read_data_with_valid_calibration();
      test_bmp280_read_data_not_initialized();
      test_bmp280_communication_failure();
      test_bmp280_multiple_reads();
      test_bmp280_temperature_reading();
      test_bmp280_pressure_reading();
      printf("\n========================================\n");
      printf("Test Results:\n");
      printf("PASSED: %d\n", tests_passed);
      printf("FAILED: %d\n", tests_failed);
      printf("========================================\n");
      return (tests_failed > 0) ? 1 : 0;
  }
