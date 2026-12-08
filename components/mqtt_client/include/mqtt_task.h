
#ifndef MQTT_TASK_H
#define MQTT_TASK_H

#include "esp_err.h"

esp_err_t mqtt_app_start(void);
void mqtt_test_task(void *pvParameters);

#endif
