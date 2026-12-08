#include <stdio.h>
#include "mqtt_task.h"
#include "mqtt_client.h"
#include "esp_log.h"
#include "esp_event.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "include/sensor_data.h"

static const char *TAG = "MQTT_CLIENT";

static esp_mqtt_client_handle_t mqtt_client = NULL;

#define MQTT_BROKER_URI "mqtt://host.wokwi.internal:1883"

static void mqtt_event_handler(
    void *handler_args,
    esp_event_base_t base,
    int32_t event_id,
    void *event_data)
{
    switch (event_id) {

        case MQTT_EVENT_CONNECTED:
            ESP_LOGI(TAG, "Connected to MQTT broker!");
            break;

        case MQTT_EVENT_DISCONNECTED:
            ESP_LOGW(TAG, "Disconnected from MQTT broker");
            break;

        case MQTT_EVENT_ERROR:
            ESP_LOGE(TAG, "MQTT connection error");
            break;

        default:
            break;
    }
}

esp_err_t mqtt_app_start(void)
{
    const esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = MQTT_BROKER_URI,
    };

    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);

    if (mqtt_client == NULL) {
        ESP_LOGE(TAG, "Failed to initialize MQTT client");
        return ESP_FAIL;
    }

    esp_err_t ret = esp_mqtt_client_register_event(
        mqtt_client,
        ESP_EVENT_ANY_ID,
        mqtt_event_handler,
        NULL
    );

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register MQTT event handler");
        return ret;
    }

    ret = esp_mqtt_client_start(mqtt_client);

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start MQTT client");
        return ret;
    }

    ESP_LOGI(TAG, "MQTT client started");

    return ESP_OK;
}


void mqtt_test_task(void *pvParameters)
{
    QueueHandle_t mqtt_queue = (QueueHandle_t)pvParameters;

    sensor_data_t data;
    char payload[128];

    while (1) {
        if (xQueueReceive(mqtt_queue, &data, portMAX_DELAY) == pdTRUE) {

            snprintf(payload, sizeof(payload),
                     "{\"raw_value\":%d,\"percentage\":%d}",
                     data.raw_value,
                     data.percentage);

            int msg_id = esp_mqtt_client_publish(
                mqtt_client,
                "iot/telemetry",
                payload,
                0,
                1,
                0
            );

            if (msg_id >= 0) {
                ESP_LOGI(TAG,
                         "Published: %s (message ID: %d)",
                         payload,
                         msg_id);
            } else {
                ESP_LOGE(TAG, "Failed to publish MQTT message");
            }
        }
    }
}

