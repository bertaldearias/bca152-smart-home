#include <stdint.h>

#include "sht31.h"

#include <stdbool.h>
#include "driver/gpio.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/i2c_master.h"

#define SHT31_SDA_GPIO GPIO_NUM_8
#define SHT31_SCL_GPIO GPIO_NUM_9

#define SHT31_I2C_ADDRESS 0x44

static const char *TAG = "SHT31";

static i2c_master_bus_handle_t i2c_bus;
static i2c_master_dev_handle_t sht31_device;

static bool initialized = false;

/* CRC-8 CHECK */

static uint8_t sht31_crc8(const uint8_t *data, int length)
{
    uint8_t crc = 0xFF;

    for (int i = 0; i < length; i++) {
        crc ^= data[i];

        for (int bit = 0; bit < 8; bit++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ 0x31;
            } else {
                crc <<= 1;
            }
        }
    }

    return crc;
}

/* INITIALIZE SENSOR */

esp_err_t sht31_init(void)
{
    if (initialized) {
        return ESP_OK;
    }

    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = SHT31_SDA_GPIO,
        .scl_io_num = SHT31_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true
    };

    esp_err_t err = i2c_new_master_bus(
        &bus_config,
        &i2c_bus
    );

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "I2C initialization failed: %s",
                 esp_err_to_name(err));
        return err;
    }

    i2c_device_config_t device_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = SHT31_I2C_ADDRESS,
        .scl_speed_hz = 100000
    };

    err = i2c_master_bus_add_device(
        i2c_bus,
        &device_config,
        &sht31_device
    );

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Device initialization failed: %s",
                 esp_err_to_name(err));
        return err;
    }

    initialized = true;

    ESP_LOGI(TAG, "SHT31 initialized successfully");

    return ESP_OK;
}

/* READ TEMPERATURE AND HUMIDITY */

esp_err_t sht31_read(float *temperature, float *humidity)
{
    if (!initialized || temperature == NULL || humidity == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    uint8_t command[2] = {0x24, 0x00};
    uint8_t data[6];

    esp_err_t err = i2c_master_transmit(
        sht31_device,
        command,
        sizeof(command),
        1000
    );

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Measurement command failed");
        return err;
    }

    vTaskDelay(pdMS_TO_TICKS(20));

    err = i2c_master_receive(
        sht31_device,
        data,
        sizeof(data),
        1000
    );

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Sensor reading failed");
        return err;
    }

    /* VERIFY CRC */

    if (sht31_crc8(data, 2) != data[2] ||
        sht31_crc8(data + 3, 2) != data[5]) {

        ESP_LOGE(TAG, "CRC verification failed");
        return ESP_ERR_INVALID_CRC;
    }

    /* CONVERT RAW VALUES */

    uint16_t raw_temperature =
        ((uint16_t)data[0] << 8) | data[1];

    uint16_t raw_humidity =
        ((uint16_t)data[3] << 8) | data[4];

    *temperature =
        -45.0f + (175.0f * raw_temperature / 65535.0f);

    *humidity =
        100.0f * raw_humidity / 65535.0f;

    return ESP_OK;
}
