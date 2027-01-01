#include <stdint.h>
#include "lcd_task.h"

#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_rom_sys.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

static const char *TAG = "LCD_TASK";

#define LCD_I2C_PORT       I2C_NUM_0
#define LCD_SDA_PIN        GPIO_NUM_21
#define LCD_SCL_PIN        GPIO_NUM_22
#define LCD_I2C_ADDRESS    0x27

#define LCD_COLUMNS        16
#define LCD_ROWS           2

#define LCD_BACKLIGHT  0x08
#define LCD_ENABLE     0x04
#define LCD_RS         0x01
#define LCD_COMMAND  0x00
#define LCD_DATA     LCD_RS

// Function prototypes
static esp_err_t lcd_command(uint8_t command);
static esp_err_t lcd_write_char(char character);
static esp_err_t lcd_send_byte(uint8_t data, uint8_t mode);
static esp_err_t lcd_write_nibble(uint8_t nibble, uint8_t mode);
static esp_err_t lcd_initialize(void);
static esp_err_t lcd_set_cursor(uint8_t column, uint8_t row);
static esp_err_t lcd_i2c_write(uint8_t data);

static esp_err_t lcd_command(uint8_t command)
{
    return lcd_send_byte(command, LCD_COMMAND);
}

static esp_err_t lcd_write_char(char character)
{
    return lcd_send_byte((uint8_t)character, LCD_DATA);
}

static i2c_master_bus_handle_t i2c_bus = NULL;
static i2c_master_dev_handle_t lcd_device = NULL;

esp_err_t lcd_task_init(void)
{
    i2c_master_bus_config_t bus_config = {
        .i2c_port = LCD_I2C_PORT,
        .sda_io_num = LCD_SDA_PIN,
        .scl_io_num = LCD_SCL_PIN,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true
    };

    esp_err_t err = i2c_new_master_bus(&bus_config, &i2c_bus);

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to create I2C bus: %s", esp_err_to_name(err));
        return err;
    }

    i2c_device_config_t dev_config = {
    .dev_addr_length = I2C_ADDR_BIT_LEN_7,
    .device_address = LCD_I2C_ADDRESS,
    .scl_speed_hz = 100000
    };

    err = i2c_master_bus_add_device(i2c_bus, &dev_config, &lcd_device);

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to create LCD device: %s", esp_err_to_name(err));
        return err;
    }

    err = lcd_initialize();

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "LCD initialization failed");
        return err;
    }

    ESP_LOGI(TAG, "LCD initialized successfully");

    return ESP_OK;
}

void lcd_task(void *pvParameters)
{
    QueueHandle_t keypad_queue = (QueueHandle_t)pvParameters;

    if (keypad_queue == NULL)
    {
        ESP_LOGE(TAG, "Keypad queue is NULL");
        vTaskDelete(NULL);
        return;
    }

    char key;
    uint8_t position = 0;

    while (1)
    {
        if (xQueueReceive(keypad_queue, &key, portMAX_DELAY) == pdTRUE)
        {
            if (position >= LCD_COLUMNS * LCD_ROWS)
            {
                lcd_command(0x01);
                vTaskDelay(pdMS_TO_TICKS(2));
                position = 0;
            }

            uint8_t row = position / LCD_COLUMNS;
            uint8_t column = position % LCD_COLUMNS;

            esp_err_t err = lcd_set_cursor(column, row);

            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "Failed to set LCD cursor");
                continue;
            }

            err = lcd_write_char(key);

            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "Failed to write character");
                continue;
            }

            position++;
        }
    }
}

static esp_err_t lcd_initialize(void)
{
    esp_err_t err;

    vTaskDelay(pdMS_TO_TICKS(50));

    err = lcd_write_nibble(0x30, LCD_COMMAND);
    if (err != ESP_OK) return err;

    vTaskDelay(pdMS_TO_TICKS(5));

    err = lcd_write_nibble(0x30, LCD_COMMAND);
    if (err != ESP_OK) return err;

    esp_rom_delay_us(150);

    err = lcd_write_nibble(0x30, LCD_COMMAND);
    if (err != ESP_OK) return err;

    err = lcd_write_nibble(0x20, LCD_COMMAND);
    if (err != ESP_OK) return err;

    err = lcd_command(0x28); // 4 bitų režimas, 2 eilutės
    if (err != ESP_OK) return err;

    err = lcd_command(0x0C); // Ekranas įjungtas, žymeklis paslėptas
    if (err != ESP_OK) return err;

    err = lcd_command(0x06); // Žymeklis juda į dešinę
    if (err != ESP_OK) return err;

    err = lcd_command(0x01); // Išvalome ekraną
    if (err != ESP_OK) return err;

    vTaskDelay(pdMS_TO_TICKS(2));

    return ESP_OK;
}

static esp_err_t lcd_set_cursor(uint8_t column, uint8_t row)
{
    uint8_t address;

    if (row >= LCD_ROWS || column >= LCD_COLUMNS)
        return ESP_ERR_INVALID_ARG;

    address = (row == 0) ? 0x00 : 0x40;

    return lcd_command(0x80 | (address + column));
}


static esp_err_t lcd_i2c_write(uint8_t data)
{
    return i2c_master_transmit(
        lcd_device,
        &data,
        1,
        1000
    );
}

static esp_err_t lcd_write_nibble(uint8_t nibble, uint8_t mode)
{
    uint8_t output = (nibble & 0xF0) | mode | LCD_BACKLIGHT;

    // Įjungiame E signalą
    esp_err_t err = lcd_i2c_write(output | LCD_ENABLE);

    if (err != ESP_OK)
    {
        return err;
    }

    esp_rom_delay_us(1);

    // Išjungiame E signalą
    err = lcd_i2c_write(output);

    if (err != ESP_OK)
    {
        return err;
    }

    esp_rom_delay_us(50);

    return ESP_OK;
}

static esp_err_t lcd_send_byte(uint8_t data, uint8_t mode)
{
    // 1. Siunčiame aukštesnius 4 bitus
    esp_err_t err = lcd_write_nibble(data & 0xF0, mode);

    if (err != ESP_OK)
    {
        return err;
    }

    // 2. Siunčiame žemesnius 4 bitus
    err = lcd_write_nibble((data << 4) & 0xF0, mode);

    if (err != ESP_OK)
    {
        return err;
    }

    return ESP_OK;
}