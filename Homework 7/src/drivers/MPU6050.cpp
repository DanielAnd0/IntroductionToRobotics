
#include "MPU6050.hpp"

#include <cstddef>
#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

constexpr gpio_num_t SDA_PIN = GPIO_NUM_25;
constexpr gpio_num_t SCL_PIN = GPIO_NUM_26;

constexpr uint8_t MPU_ADDR = 0x68;
constexpr uint8_t WHO_AM_I = 0x75;
constexpr uint8_t PWR_MGMT_1 = 0x6B;
constexpr uint8_t ACCEL_CONFIG = 0x1C;
constexpr uint8_t ACCEL_XOUT_H = 0x3B;

static const char *TAG = "MPU6050";

i2c_master_bus_handle_t i2cBus = nullptr;
i2c_master_dev_handle_t mpu = nullptr;

esp_err_t writeRegister(uint8_t reg, uint8_t value) {
    uint8_t data[] = {reg, value};

    return i2c_master_transmit(mpu, data, sizeof(data), 100);
}

esp_err_t readRegisters(uint8_t reg, uint8_t *data, size_t length) {
    return i2c_master_transmit_receive(
        mpu, &reg, 1, data, length, 100
    );
}

int16_t combineBytes(uint8_t high, uint8_t low) {
    uint16_t value =
        (static_cast<uint16_t>(high) << 8) | low;

    return static_cast<int16_t>(value);
}

esp_err_t initMPU6050() {
    i2c_master_bus_config_t busConfig = {};

    busConfig.i2c_port = I2C_NUM_0;
    busConfig.sda_io_num = SDA_PIN;
    busConfig.scl_io_num = SCL_PIN;
    busConfig.clk_source = I2C_CLK_SRC_DEFAULT;
    busConfig.glitch_ignore_cnt = 7;
    busConfig.flags.enable_internal_pullup = true;

    esp_err_t err = i2c_new_master_bus(&busConfig, &i2cBus);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C initialization failed");
        return err;
    }

    i2c_device_config_t deviceConfig = {};

    deviceConfig.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    deviceConfig.device_address = MPU_ADDR;
    deviceConfig.scl_speed_hz = 100000;

    err = i2c_master_bus_add_device(i2cBus, &deviceConfig, &mpu);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Device registration failed");
        return err;
    }

    uint8_t identity = 0;

    err = readRegisters(WHO_AM_I, &identity, 1);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "WHO_AM_I read failed");
        return err;
    }

    ESP_LOGI(TAG, "WHO_AM_I = 0x%02X", identity);

    if (identity != MPU_ADDR) {
        ESP_LOGE(TAG, "Unexpected device identity");
        return ESP_ERR_INVALID_RESPONSE;
    }

    err = writeRegister(PWR_MGMT_1, 0x00);
    if (err != ESP_OK) return err;

    vTaskDelay(pdMS_TO_TICKS(100));

    err = writeRegister(ACCEL_CONFIG, 0x00);
    if (err != ESP_OK) return err;

    ESP_LOGI(TAG, "MPU6050 initialized successfully");

    return ESP_OK;
}

esp_err_t readMPU6050(MPU6050Data &data) {
    uint8_t raw[6] = {};

    esp_err_t err = readRegisters(
        ACCEL_XOUT_H, raw, sizeof(raw)
    );

    if (err != ESP_OK) return err;

    data.ax = combineBytes(raw[0], raw[1]);
    data.ay = combineBytes(raw[2], raw[3]);
    data.az = combineBytes(raw[4], raw[5]);

    return ESP_OK;
}

int detectTilt(float axG) {
    if (axG < -0.4f) {
        return -1; // Stanga
    }

    if (axG > 0.4f) {
        return 1; // Dreapta
    }

    return 0; // Pozitie neutra
}