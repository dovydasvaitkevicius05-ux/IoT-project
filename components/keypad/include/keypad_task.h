#ifndef KEYPAD_TASK_H
#define KEYPAD_TASK_H

#include "esp_err.h"

esp_err_t keypad_task_init(void);
void keypad_task(void *pvParameters);

#endif