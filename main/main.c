#include <stdio.h>
#include <esp_log.h>
#include "sensors.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "Main";

void app_main(void)
{
    
    esp_err_t ret = sensors_adc_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize sensors");
        return;
    }

    ESP_LOGI(TAG, "IoT Telemetry Gateway starting...");
    ESP_LOGI(TAG, "ESP-IDF initialized");
    ESP_LOGI(TAG, "System ready");

    if (pdPASS != xTaskCreate(sensor_task, "sensor_task", 2048, NULL, 3, NULL)) {
        ESP_LOGE(TAG, "Failed to create sensor task");
    }

    if (pdPASS != xTaskCreate(processing_task, "processing_task", 2048, NULL, 3, NULL)) {
        ESP_LOGE(TAG, "Failed to create processing task");
    }
    
}
