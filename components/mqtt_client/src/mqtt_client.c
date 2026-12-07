#include "mqtt_client.h"
#include "freertos/FreeRTOS.h"
#include "esp_log.h"
#include "freertos/queue.h"
#include "include/sensor_data.h"

static const char *TAG = "MQTT_CLIENT";

void mqtt_test_task(void *pvParameters)
{
    QueueHandle_t mqtt_queue = (QueueHandle_t)pvParameters;

    sensor_data_t data;

    while (1) {
        if (xQueueReceive(mqtt_queue, &data, portMAX_DELAY) == pdTRUE) {

            ESP_LOGI(TAG,
                     "Received: ADC=%d, Percentage=%d%%",
                     data.raw_value,
                     data.percentage);
        }
    }
}