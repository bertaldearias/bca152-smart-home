
#include <stdio.h>
#include <stdbool.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <esp_log.h>
#include <esp_err.h>
#include <nvs_flash.h>

#include <iot_button.h>
#include <button_gpio.h>
#include <app_reset.h>

#include <esp_rmaker_core.h>
#include <esp_rmaker_standard_types.h>
#include <esp_rmaker_standard_params.h>
#include <esp_rmaker_standard_devices.h>
#include <esp_rmaker_ota.h>

#include <app_network.h>

#include "sht31.h"
#include "ldr.h"

/* HARDWARE CONFIGURATION */

#define WIFI_RESET_GPIO GPIO_NUM_0
#define WIFI_RESET_BUTTON_TIMEOUT 3
#define FACTORY_RESET_BUTTON_TIMEOUT 10

/* SENSOR AND CLOUD REPORTING INTERVALS */

#define SENSOR_READ_INTERVAL_MS 5000
#define CLOUD_REPORT_INTERVAL_MS 30000

static const char *TAG = "MULTISENSOR";

/* RAINMAKER PARAMETERS */

static esp_rmaker_param_t *temperature_param;
static esp_rmaker_param_t *humidity_param;
static esp_rmaker_param_t *light_param;

/* BOOT BUTTON INITIALIZATION */

static void init_wifi_reset_button(void)
{
    button_config_t btn_cfg = {
        .long_press_time = 0,
        .short_press_time = 0,
    };

    button_gpio_config_t gpio_cfg = {
        .gpio_num = WIFI_RESET_GPIO,
        .active_level = 0,
        .enable_power_save = false,
    };

    button_handle_t btn_handle = NULL;

    esp_err_t err = iot_button_new_gpio_device(
        &btn_cfg,
        &gpio_cfg,
        &btn_handle
    );

    if (err != ESP_OK || btn_handle == NULL) {
        ESP_LOGE(
            TAG,
            "Failed to initialize BOOT reset button: %s",
            esp_err_to_name(err)
        );
        return;
    }

    app_reset_button_register(
        btn_handle,
        WIFI_RESET_BUTTON_TIMEOUT,
        FACTORY_RESET_BUTTON_TIMEOUT
    );

    ESP_LOGI(
        TAG,
        "BOOT button registered: 3s Wi-Fi reset, 10s factory reset"
    );
}

/* SENSOR TASK */

static void sensor_task(void *arg)
{
    vTaskDelay(pdMS_TO_TICKS(3000));

    float temperature = 0.0f;
    float humidity = 0.0f;

    float last_reported_temperature = 0.0f;
    float last_reported_humidity = 0.0f;

    bool is_bright = false;
    bool last_reported_light = false;

    bool temperature_reported = false;
    bool humidity_reported = false;
    bool light_reported = false;

    TickType_t last_report_time =
        xTaskGetTickCount() -
        pdMS_TO_TICKS(CLOUD_REPORT_INTERVAL_MS);

    while (1) {

        bool sht31_valid = false;

        /* READ SHT31 */

        esp_err_t result = sht31_read(
            &temperature,
            &humidity
        );

        if (result == ESP_OK) {
            sht31_valid = true;

            ESP_LOGI(
                TAG,
                "Temperature: %.2f C",
                temperature
            );

            ESP_LOGI(
                TAG,
                "Humidity: %.2f %%",
                humidity
            );
        } else {
            ESP_LOGE(
                TAG,
                "SHT31 read failed: %s",
                esp_err_to_name(result)
            );
        }

        /* READ DIGITAL LDR */

        is_bright = ldr_is_bright();

        ESP_LOGI(
            TAG,
            "Light Status: %s",
            is_bright ? "Bright" : "Dark"
        );

        /* CHECK CLOUD REPORT INTERVAL */

        TickType_t now = xTaskGetTickCount();

        if ((now - last_report_time) >=
            pdMS_TO_TICKS(CLOUD_REPORT_INTERVAL_MS)) {

            ESP_LOGI(
                TAG,
                "Checking sensor values for cloud reporting..."
            );

            /* REPORT TEMPERATURE IF CHANGED */

            if (sht31_valid &&
                (!temperature_reported ||
                 temperature != last_reported_temperature)) {

                esp_err_t report_result =
                    esp_rmaker_param_update_and_report(
                        temperature_param,
                        esp_rmaker_float(temperature)
                    );

                if (report_result == ESP_OK) {
                    last_reported_temperature = temperature;
                    temperature_reported = true;
                } else {
                    ESP_LOGW(
                        TAG,
                        "Temperature report failed: %s",
                        esp_err_to_name(report_result)
                    );
                }
            }

            /* REPORT HUMIDITY IF CHANGED */

            if (sht31_valid &&
                (!humidity_reported ||
                 humidity != last_reported_humidity)) {

                esp_err_t report_result =
                    esp_rmaker_param_update_and_report(
                        humidity_param,
                        esp_rmaker_float(humidity)
                    );

                if (report_result == ESP_OK) {
                    last_reported_humidity = humidity;
                    humidity_reported = true;
                } else {
                    ESP_LOGW(
                        TAG,
                        "Humidity report failed: %s",
                        esp_err_to_name(report_result)
                    );
                }
            }

            /* REPORT LIGHT STATUS IF CHANGED */

            if (!light_reported ||
                is_bright != last_reported_light) {

                esp_err_t report_result =
                    esp_rmaker_param_update_and_report(
                        light_param,
                        esp_rmaker_str(
                            is_bright ? "Bright" : "Dark"
                        )
                    );

                if (report_result == ESP_OK) {
                    last_reported_light = is_bright;
                    light_reported = true;
                } else {
                    ESP_LOGW(
                        TAG,
                        "Light status report failed: %s",
                        esp_err_to_name(report_result)
                    );
                }
            }

            last_report_time = now;
        }

        /* READ SENSORS EVERY 5 SECONDS */

        vTaskDelay(
            pdMS_TO_TICKS(SENSOR_READ_INTERVAL_MS)
        );
    }
}

/* MAIN APPLICATION */

void app_main(void)
{
    ESP_LOGI(
        TAG,
        "Starting ESP32-S3 RainMaker Multisensor"
    );

    /* NVS INITIALIZATION */

    esp_err_t err = nvs_flash_init();

    if (err == ESP_ERR_NVS_NO_FREE_PAGES ||
        err == ESP_ERR_NVS_NEW_VERSION_FOUND) {

        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }

    ESP_ERROR_CHECK(err);

    /* NETWORK INITIALIZATION */

    app_network_init();

    /* INITIALIZE BOOT BUTTON */

    init_wifi_reset_button();

    /* INITIALIZE SHT31 */

    ESP_ERROR_CHECK(sht31_init());

    ESP_LOGI(TAG, "SHT31 initialized successfully");

    /* INITIALIZE LDR */

    ESP_ERROR_CHECK(ldr_init());

    ESP_LOGI(TAG, "Digital LDR initialized successfully");

    /* RAINMAKER INITIALIZATION */

    esp_rmaker_config_t rainmaker_cfg = {
        .enable_time_sync = false
    };

    esp_rmaker_node_t *node = esp_rmaker_node_init(
        &rainmaker_cfg,
        "ESP32-S3 Multisensor",
        "Multisensor"
    );

    if (!node) {
        ESP_LOGE(
            TAG,
            "RainMaker node initialization failed"
        );
        return;
    }

    /* CREATE MULTISENSOR DEVICE */

    esp_rmaker_device_t *device =
        esp_rmaker_device_create(
            "Multisensor",
            NULL,
            NULL
        );

    if (!device) {
        ESP_LOGE(
            TAG,
            "Device creation failed"
        );
        return;
    }

    /* TEMPERATURE PARAMETER */

    temperature_param = esp_rmaker_param_create(
        "Temperature",
        ESP_RMAKER_PARAM_TEMPERATURE,
        esp_rmaker_float(0),
        PROP_FLAG_READ
    );

    /* HUMIDITY PARAMETER */

    humidity_param = esp_rmaker_param_create(
        "Humidity",
        "esp.param.humidity",
        esp_rmaker_float(0),
        PROP_FLAG_READ
    );

    /* LIGHT STATUS PARAMETER */

    light_param = esp_rmaker_param_create(
        "Light Status",
        NULL,
        esp_rmaker_str("Unknown"),
        PROP_FLAG_READ
    );

    if (!temperature_param ||
        !humidity_param ||
        !light_param) {

        ESP_LOGE(TAG, "Failed to create RainMaker parameters");
        return;
    }

    /* ADD PARAMETERS */

    esp_rmaker_device_add_param(
        device,
        temperature_param
    );

    esp_rmaker_device_add_param(
        device,
        humidity_param
    );

    esp_rmaker_device_add_param(
        device,
        light_param
    );

    esp_rmaker_device_assign_primary_param(
        device,
        temperature_param
    );

    esp_rmaker_node_add_device(
        node,
        device
    );

    /* START RAINMAKER */

    esp_rmaker_ota_enable_default();

    ESP_ERROR_CHECK(
        esp_rmaker_start()
    );

    /* START NETWORK */

    err = app_network_start(POP_TYPE_RANDOM);

    if (err != ESP_OK) {
        ESP_LOGE(
            TAG,
            "Network start failed: %s",
            esp_err_to_name(err)
        );
        return;
    }

    /* START SENSOR TASK */

    BaseType_t task_result = xTaskCreate(
        sensor_task,
        "sensor_task",
        4096,
        NULL,
        5,
        NULL
    );

    if (task_result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create sensor task");
    }
}
