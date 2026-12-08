
#include "LCD.hpp"

#include "driver/gpio.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// LCD pin assignments
constexpr gpio_num_t LCD_RS = GPIO_NUM_23;
constexpr gpio_num_t LCD_E = GPIO_NUM_22;

constexpr gpio_num_t LCD_DATA[4] = {
    GPIO_NUM_21,
    GPIO_NUM_19,
    GPIO_NUM_18,
    GPIO_NUM_17
};

void lcdWriteNibble(uint8_t value)
{
    for (int i = 0; i < 4; i++)
    {
        gpio_set_level(
            LCD_DATA[i],
            (value >> i) & 1
        );
    }

    esp_rom_delay_us(1);

    gpio_set_level(LCD_E, 1);
    esp_rom_delay_us(2);
    gpio_set_level(LCD_E, 0);

    esp_rom_delay_us(1);
}

void lcdWriteByte(uint8_t value, bool data)
{
    gpio_set_level(LCD_RS, data ? 1 : 0);

    lcdWriteNibble(value >> 4);
    lcdWriteNibble(value & 0x0F);

    esp_rom_delay_us(50);
}

void lcdCommand(uint8_t command)
{
    lcdWriteByte(command, false);

    if (command == 0x01 || command == 0x02)
    {
        esp_rom_delay_us(2000);
    }
}

void lcdData(uint8_t value)
{
    lcdWriteByte(value, true);
}

void lcdSetCursor(uint8_t column, uint8_t row)
{
    if (column >= 16 || row >= 2)
        return;

    lcdCommand((row == 0 ? 0x80 : 0xC0) + column);
}

void lcdPrint(const char *text)
{
    while (*text)
    {
        lcdData(static_cast<uint8_t>(*text++));
    }
}

void configureLcd()
{
    gpio_config_t config = {};

    config.pin_bit_mask =
        (1ULL << LCD_RS) |
        (1ULL << LCD_E);

    for (gpio_num_t pin : LCD_DATA)
    {
        config.pin_bit_mask |= (1ULL << pin);
    }

    config.mode = GPIO_MODE_OUTPUT;
    config.pull_up_en = GPIO_PULLUP_DISABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;

    ESP_ERROR_CHECK(gpio_config(&config));

    gpio_set_level(LCD_RS, 0);
    gpio_set_level(LCD_E, 0);

    // Wait for LCD power-up.
    vTaskDelay(pdMS_TO_TICKS(50));

    // Initialize 4-bit mode.
    lcdWriteNibble(0x03);
    esp_rom_delay_us(5000);

    lcdWriteNibble(0x03);
    esp_rom_delay_us(5000);

    lcdWriteNibble(0x03);
    esp_rom_delay_us(200);

    lcdWriteNibble(0x02);

    lcdCommand(0x28); // 4-bit, 2 lines
    lcdCommand(0x08); // Display OFF
    lcdCommand(0x01); // Clear display
    lcdCommand(0x06); // Entry mode
    lcdCommand(0x0C); // Display ON, cursor OFF
}
void lcdCreateChar(uint8_t slot, const uint8_t pattern[8])
{
    if (slot >= 8)
        return;

    lcdCommand(0x40 | (slot << 3));

    for (int i = 0; i < 8; i++)
    {
        lcdData(pattern[i] & 0x1F);
    }
}