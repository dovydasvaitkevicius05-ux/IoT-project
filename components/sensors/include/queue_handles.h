#ifndef QUEUE_HANDLES_H
#define QUEUE_HANDLES_H

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

typedef struct {
    QueueHandle_t sensor_queue;
    QueueHandle_t mqtt_queue;
    QueueHandle_t lcd_queue;
} queue_handles_t;

#endif