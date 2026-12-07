#ifndef CONNECTIVITY_H
#define CONNECTIVITY_H

#include "esp_err.h"

esp_err_t wifi_init(void);
esp_err_t wifi_wait_for_connection(void);

#endif