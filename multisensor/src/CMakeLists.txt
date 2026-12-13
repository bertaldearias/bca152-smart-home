idf_component_register(
    SRCS
        "main.c"
        "sht31.c"
        "ldr.c"

    INCLUDE_DIRS
        "."

    REQUIRES
        esp_driver_gpio
        esp_driver_i2c
        esp_timer
        esp_event
        nvs_flash
        esp_rainmaker
        rmaker_app_network
        rmaker_app_reset
        button
)
