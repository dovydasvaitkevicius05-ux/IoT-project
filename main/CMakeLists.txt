idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES connectivity sensors mqtt_client lcd_screen keypad
)