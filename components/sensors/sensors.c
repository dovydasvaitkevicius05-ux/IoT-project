#include "sensors.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"


static const char *TAG = "SENSORS";

static adc_oneshot_unit_handle_t adc1_handle;

esp_err_t sensors_adc_init(void)
{
    adc_oneshot_unit_init_cfg_t init_config = {.unit_id = ADC_UNIT_1};
    esp_err_t ret = adc_oneshot_new_unit(&init_config, &adc1_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize ADC");
        return ret;
    }

    adc_oneshot_chan_cfg_t config = {.bitwidth = ADC_BITWIDTH_DEFAULT, .atten = ADC_ATTEN_DB_12};
    ret = adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL_6, &config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure ADC channel");
        return ret;
    }

    ESP_LOGI(TAG, "ADC initialized");
    return ESP_OK;
}

esp_err_t sensors_read_potentiometer(int *value)
{
    int adc_raw;
    esp_err_t ret = adc_oneshot_read(adc1_handle, ADC_CHANNEL_6, &adc_raw);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to read potentiometer");
        return ret;
    }
    *value = adc_raw;
    return ESP_OK;
}

int latest_sensor_value = 0;

void sensor_task(void *pvParameters)
{
    while (1)
    {
        esp_err_t ret = sensors_read_potentiometer(&latest_sensor_value);

        if (ret != ESP_OK)
        {
            ESP_LOGE(TAG, "Failed to read potentiometer");
            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void processing_task(void *pvParameters)
{
    while (1)
    {
        int percentage = (latest_sensor_value * 100) / 4095;

        ESP_LOGI(TAG,
                 "Processing task: Potentiometer percentage: %d%%",
                 percentage);

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}