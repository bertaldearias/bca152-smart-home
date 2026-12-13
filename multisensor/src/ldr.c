#include "ldr.h"

#include "esp_log.h"
#include "driver/gpio.h"

#define LDR_GPIO GPIO_NUM_4

/*
 * Default assumption:
 * LOW  = Bright
 * HIGH = Dark
 *
 * I-verify ni pinaagi sa actual testing.
 * Kung baliktad ang resulta, ilisi ang 0 og 1.
 */
#define LDR_BRIGHT_LEVEL 0

static const char *TAG = "LDR";

static bool initialized = false;

/* INITIALIZE LDR */

esp_err_t ldr_init(void)
{
    gpio_config_t config = {
        .pin_bit_mask = (1ULL << LDR_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    esp_err_t err = gpio_config(&config);

    if (err != ESP_OK) {
        ESP_LOGE(TAG, "LDR initialization failed: %s",
                 esp_err_to_name(err));
        return err;
    }

    initialized = true;

    ESP_LOGI(TAG, "LDR initialized on GPIO %d", LDR_GPIO);

    return ESP_OK;
}

/* CHECK LIGHT STATUS */

bool ldr_is_bright(void)
{
    if (!initialized) {
        ESP_LOGE(TAG, "LDR is not initialized");
        return false;
    }

    int level = gpio_get_level(LDR_GPIO);

    ESP_LOGI(TAG, "Digital output: %d", level);

    return (level == LDR_BRIGHT_LEVEL);
}
