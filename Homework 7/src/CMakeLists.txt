
idf_component_register(
    SRCS
        "main.cpp"
        "drivers/LCD.cpp"
        "drivers/MPU6050.cpp"
        "drivers/Ultrasonic.cpp"
        "game/Scene.cpp"
        "drivers/Buzzer.cpp"

    INCLUDE_DIRS
        "."
        "drivers"
        "game"

    PRIV_REQUIRES
        esp_driver_gpio
        esp_timer
        esp_rom
        freertos
        esp_driver_i2c
        log
)
