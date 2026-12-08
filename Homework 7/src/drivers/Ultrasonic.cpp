
#include "Ultrasonic.hpp"
#include "esp_rom_sys.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define TRIG_PIN GPIO_NUM_14
#define ECHO_PIN GPIO_NUM_27

esp_err_t initUltrasonic()
{
    gpio_config_t trigConfig = {};
    trigConfig.pin_bit_mask = 1ULL << TRIG_PIN;
    trigConfig.mode = GPIO_MODE_OUTPUT;
    trigConfig.pull_down_en = GPIO_PULLDOWN_DISABLE;
    trigConfig.pull_up_en = GPIO_PULLUP_DISABLE;
    trigConfig.intr_type = GPIO_INTR_DISABLE;

    esp_err_t err = gpio_config(&trigConfig);
    if (err != ESP_OK)
        return err;

    gpio_config_t echoConfig = {};
    echoConfig.pin_bit_mask = 1ULL << ECHO_PIN;
    echoConfig.mode = GPIO_MODE_INPUT;
    echoConfig.pull_down_en = GPIO_PULLDOWN_DISABLE;
    echoConfig.pull_up_en = GPIO_PULLUP_DISABLE;
    echoConfig.intr_type = GPIO_INTR_DISABLE;

    err = gpio_config(&echoConfig);
    if (err != ESP_OK)
        return err;

    gpio_set_level(TRIG_PIN, 0);

    return ESP_OK;
}

float readDistance()
{
    gpio_set_level(TRIG_PIN, 0);
    esp_rom_delay_us(2);

    gpio_set_level(TRIG_PIN, 1);
    esp_rom_delay_us(10);
    gpio_set_level(TRIG_PIN, 0);

    int64_t startWait = esp_timer_get_time();

    while (gpio_get_level(ECHO_PIN) == 0)
    {
        if (esp_timer_get_time() - startWait > 30000)
            return -1.0f;
    }

    int64_t startTime = esp_timer_get_time();

    while (gpio_get_level(ECHO_PIN) == 1)
    {
        if (esp_timer_get_time() - startTime > 30000)
            return -1.0f;
    }

    int64_t endTime = esp_timer_get_time();

    float duration = (float)(endTime - startTime);

    return duration / 58.0f;
}
