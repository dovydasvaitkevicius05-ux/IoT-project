#include <stdio.h>
#include <esp_log.h>
#include "sensors.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "Main";

void app_main(void)
{
    sensors_adc_init();

    ESP_LOGI(TAG, "IoT Telemetry Gateway starting...");
    ESP_LOGI(TAG, "ESP-IDF initialized");
    ESP_LOGI(TAG, "System ready");

    while (1){
        int value = sensors_read_potentiometer();

        ESP_LOGI(TAG,"Potentiometer value: %d", value);

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
