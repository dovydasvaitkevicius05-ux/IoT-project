
#include <stdio.h>
#include "esp_log.h"

#include "sensors.h"
#include "connectivity.h"
#include "mqtt_task.h"
#include "keypad_task.h"
#include "lcd_task.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "include/sensor_data.h"
#include "include/queue_handles.h"


static const char *TAG = "Main";

QueueHandle_t sensor_queue;
QueueHandle_t mqtt_queue;
QueueHandle_t keypad_queue;

void app_main(void)
{
    
    ESP_LOGI(TAG, "IoT Telemetry Gateway starting...");

    // 1. Initialize Wi-Fi
    esp_err_t ret = wifi_init();

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Wi-Fi initialization failed: %s", esp_err_to_name(ret));
        return;
    }

    // 2. Wait for Wi-Fi connection
    ret = wifi_wait_for_connection();

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Could not connect to Wi-Fi");
        return;
    }
    // 3. Initialize MQTT client
    ret = mqtt_app_start();

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "MQTT initialization failed: %s",
                esp_err_to_name(ret));
        return;
    }

    // 3. Initialize sensor ADC and keypad task
    ret = sensors_adc_init();

    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize sensors");
        return;
    }

    ret = keypad_task_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize keypad task");
        return;
    }

    ret = lcd_task_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize LCD task");
        return;
    }

    // 4. Create queues
    sensor_queue = xQueueCreate(5, sizeof(int));
    mqtt_queue = xQueueCreate(5, sizeof(sensor_data_t));
    keypad_queue = xQueueCreate(5, sizeof(char));

    if (sensor_queue == NULL ||
        mqtt_queue == NULL ||
        keypad_queue == NULL)
    {
        ESP_LOGE(TAG, "Failed to create queues");
        return;
    }
    static queue_handles_t queues;

    queues.sensor_queue = sensor_queue;
    queues.mqtt_queue = mqtt_queue;

    // 5. Create sensor task
    if (xTaskCreate(
            sensor_task,
            "sensor_task",
            2048,
            sensor_queue,
            3,
            NULL
        ) != pdPASS) {

        ESP_LOGE(TAG, "Failed to create sensor task");
        return;
    }

    // 6. Create processing task
        if (xTaskCreate(
                processing_task,
                "processing_task",
                2048,
                &queues,
                3,
                NULL
            ) != pdPASS) {

            ESP_LOGE(TAG, "Failed to create processing task");
            return;
        }
        
        if (xTaskCreate(
                mqtt_test_task,
                "mqtt_test_task",
                2048,
                queues.mqtt_queue,
                3,
                NULL
            ) != pdPASS) {

            ESP_LOGE(TAG, "Failed to create MQTT test task");
            return;
        }
        if (xTaskCreate(
        keypad_task,
        "keypad_task",
        2048,
        keypad_queue,
        3,
        NULL
            ) != pdPASS) {

            ESP_LOGE(TAG, "Failed to create keypad task");
            return;
        }
        if (xTaskCreate(
        lcd_task,
        "lcd_task",
        2048,
        keypad_queue,
        3,
        NULL
            ) != pdPASS) {

            ESP_LOGE(TAG, "Failed to create lcd task");
            return;
        }

    ESP_LOGI(TAG, "System ready!");
}
