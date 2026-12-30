#ifndef LCD_TASK_H
#define LCD_TASK_H

#include "esp_err.h"

esp_err_t lcd_task_init(void);
void lcd_task(void *pvParameters);

#endif // LCD_TASK_H