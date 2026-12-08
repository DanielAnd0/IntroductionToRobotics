#pragma once

#include <cstdint>
#include "esp_err.h"

struct MPU6050Data {
    int16_t ax;
    int16_t ay;
    int16_t az;
};

esp_err_t initMPU6050();
esp_err_t readMPU6050(MPU6050Data &data);
int detectTilt(float axG);