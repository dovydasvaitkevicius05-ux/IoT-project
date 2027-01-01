#include <stddef.h>
#include "keypad_task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

static const char *TAG = "KEYPAD_CLIENT";

static const gpio_num_t row_pins[] = {
    GPIO_NUM_13,
    GPIO_NUM_12,
    GPIO_NUM_14,
    GPIO_NUM_27
};

static const gpio_num_t col_pins[] = {
    GPIO_NUM_26,
    GPIO_NUM_25,
    GPIO_NUM_33,
    GPIO_NUM_32
};

static const char keymap[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

static esp_err_t gpio_set_level_high(void);

esp_err_t keypad_task_init(void)
{
    uint64_t row_mask = 0;
    uint64_t col_mask = 0;

    for (size_t i = 0; i < sizeof(row_pins) / sizeof(row_pins[0]); ++i)
    {
        row_mask |= (1ULL << row_pins[i]);
    }

    for (size_t i = 0; i < sizeof(col_pins) / sizeof(col_pins[0]); ++i)
    {
        col_mask |= (1ULL << col_pins[i]);
    }

    gpio_config_t row_config = {
    .pin_bit_mask = row_mask,
    .mode = GPIO_MODE_OUTPUT,
    .pull_up_en = GPIO_PULLUP_DISABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config_t col_config = {
        .pin_bit_mask = col_mask,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    esp_err_t err = gpio_config(&row_config);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to configure row pins");
        return err;
    }

    err = gpio_config(&col_config);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to configure column pins");
        return err;
    }
    
    err = gpio_set_level_high();
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to set GPIO levels high");
        return err;
    }

    ESP_LOGI(TAG, "Keypad initialized");
    return ESP_OK;
}

static esp_err_t gpio_set_level_high(void){
    for (int i = 0; i < sizeof(row_pins) / sizeof(row_pins[0]); i++)
    {
        esp_err_t ret = gpio_set_level(row_pins[i], 1);
        if(ret != ESP_OK)
        {
            ESP_LOGE(TAG, "Failed to set level for row pin %d", row_pins[i]);
            return ret;
        }
    }

    return ESP_OK;
}

static char keypad_read_key(void)
{
    if (gpio_set_level_high() != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to set GPIO levels high");
        return '\0';
    }
    for (size_t row = 0; row < sizeof(row_pins) / sizeof(row_pins[0]); ++row)
    {
        if(gpio_set_level(row_pins[row], 0) != ESP_OK)
        {
            ESP_LOGE(TAG, "Failed to set level for row pin %d", row_pins[row]);
            return '\0';
        }

        for (size_t col = 0; col < sizeof(col_pins) / sizeof(col_pins[0]); ++col)
        {
            if (gpio_get_level(col_pins[col]) == 0)
            {
                if(gpio_set_level(row_pins[row], 1) != ESP_OK)
                {
                    ESP_LOGE(TAG, "Failed to set level for row pin %d", row_pins[row]);
                    return '\0';
                }
                return keymap[row][col];
            }
        }

        if(gpio_set_level(row_pins[row], 1) != ESP_OK)
        {
            ESP_LOGE(TAG, "Failed to set level for row pin %d", row_pins[row]);
            return '\0';
        }
    }

    return '\0';
}

void keypad_task(void *pvParameters)
{
    QueueHandle_t keypad_queue = (QueueHandle_t)pvParameters;

    if (keypad_queue == NULL)
    {
        ESP_LOGE(TAG, "Keypad queue is NULL");
        vTaskDelete(NULL);
        return;
    }

    while (1)
    {
        char key = keypad_read_key();

        if (key != '\0')
        {
            // Trumpas patvirtinimas, kad tai tikras paspaudimas
            vTaskDelay(pdMS_TO_TICKS(30));

            if (keypad_read_key() == key)
            {
                ESP_LOGI(TAG, "Key pressed: %c", key);

                // Perduodame paspaustą klavišą LCD užduočiai
                if (xQueueSend(keypad_queue, &key, 0) != pdTRUE)
                {
                    ESP_LOGW(TAG, "Keypad queue is full");
                }

                // Laukiame, kol klavišas bus atleistas
                while (keypad_read_key() != '\0')
                {
                    vTaskDelay(pdMS_TO_TICKS(20));
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
