#ifndef SENSORS_H
#define SENSORS_H
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

esp_err_t sensors_adc_init(void);
esp_err_t sensors_read_potentiometer(int *value);
void sensor_task(void *pvParameters);
void processing_task(void *pvParameters);

#endif