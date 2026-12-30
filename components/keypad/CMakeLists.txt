idf_component_register(
    SRCS "src/keypad_task.c"
    INCLUDE_DIRS "include"
    REQUIRES esp_common esp_adc driver esp_driver_gpio
)