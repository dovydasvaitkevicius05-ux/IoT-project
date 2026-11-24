#include "sensors.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"


static const char *TAG = "SENSORS";

static adc_oneshot_unit_handle_t adc1_handle;

void sensors_adc_init(void)
{
    adc_oneshot_unit_init_cfg_t init_config = {.unit_id = ADC_UNIT_1};
    adc_oneshot_new_unit(&init_config, &adc1_handle);

    adc_oneshot_chan_cfg_t config = {.bitwidth = ADC_BITWIDTH_DEFAULT, .atten = ADC_ATTEN_DB_12};
    adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL_6, &config);

    ESP_LOGI(TAG, "ADC initialized");
}

int sensors_read_potentiometer(void){
    int adc_raw;
    adc_oneshot_read(adc1_handle, ADC_CHANNEL_6, &adc_raw);
    return adc_raw;
}