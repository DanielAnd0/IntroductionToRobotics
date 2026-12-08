
#include "drivers/LCD.hpp"
#include "drivers/MPU6050.hpp"
#include "drivers/Ultrasonic.hpp"
#include "game/Scene.hpp"
#include "drivers/Buzzer.hpp"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern "C" void app_main(void)
{
    configureLcd();
    uint8_t carPattern[8] = {
    0b00100,
    0b01110,
    0b11111,
    0b10101,
    0b11111,
    0b01110,
    0b01010,
    0b11011
    };

    lcdCreateChar(0, carPattern);
    ESP_ERROR_CHECK(initBuzzer());
    ESP_ERROR_CHECK(initMPU6050());
    ESP_ERROR_CHECK(initUltrasonic());

    Scene scene;

    scene.ShowStartMessage();

    vTaskDelay(pdMS_TO_TICKS(2000));

    scene.Restart();

    MPU6050Data accelerometer;

    bool brake = false;

    while (true)
{
    if (readMPU6050(accelerometer) == ESP_OK)
    {
        float axG = accelerometer.ax / 16384.0f;

        int direction = detectTilt(axG);

        // Gestionează atât deplasarea, cât și restartul.
        scene.HandleTilt(direction);
    }

    if (scene.IsRunning())
    {
        float distance = readDistance();

        if (distance > 0)
        {
            if (distance <= 10.0f)
                brake = true;
            else if (distance >= 12.0f)
                brake = false;
        }

        scene.Update(brake);
    }

    vTaskDelay(pdMS_TO_TICKS(50));
}
}
