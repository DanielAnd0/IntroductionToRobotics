
#include "Buzzer.hpp"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define BUZZER_PIN GPIO_NUM_13

#define BUZZER_MODE LEDC_LOW_SPEED_MODE
#define BUZZER_TIMER LEDC_TIMER_0
#define BUZZER_CHANNEL LEDC_CHANNEL_0

esp_err_t initBuzzer()
{
    ledc_timer_config_t timerConfig = {};

    timerConfig.speed_mode = BUZZER_MODE;
    timerConfig.duty_resolution = LEDC_TIMER_10_BIT;
    timerConfig.timer_num = BUZZER_TIMER;
    timerConfig.freq_hz = 1000;
    timerConfig.clk_cfg = LEDC_AUTO_CLK;

    esp_err_t err = ledc_timer_config(&timerConfig);

    if (err != ESP_OK)
        return err;

    ledc_channel_config_t channelConfig = {};

    channelConfig.gpio_num = BUZZER_PIN;
    channelConfig.speed_mode = BUZZER_MODE;
    channelConfig.channel = BUZZER_CHANNEL;
    channelConfig.intr_type = LEDC_INTR_DISABLE;
    channelConfig.timer_sel = BUZZER_TIMER;
    channelConfig.duty = 0;
    channelConfig.hpoint = 0;

    return ledc_channel_config(&channelConfig);
}

static void playTone(uint32_t frequency, int durationMs)
{
    ledc_set_freq(BUZZER_MODE, BUZZER_TIMER, frequency);

    ledc_set_duty(BUZZER_MODE, BUZZER_CHANNEL, 512);
    ledc_update_duty(BUZZER_MODE, BUZZER_CHANNEL);

    vTaskDelay(pdMS_TO_TICKS(durationMs));

    ledc_set_duty(BUZZER_MODE, BUZZER_CHANNEL, 0);
    ledc_update_duty(BUZZER_MODE, BUZZER_CHANNEL);
}

void playGameOverSound()
{
    playTone(400, 500);
}

void playRestartSound()
{
    playTone(1000, 150);
}
