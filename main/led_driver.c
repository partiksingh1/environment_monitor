#include "led_driver.h"

/* Setup LED pin as output */
esp_err_t led_driver_init(led_driver_t *led)
{
    if (led == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    gpio_config_t config = {0};

    config.pin_bit_mask = (1ULL << led->pin);
    config.mode = GPIO_MODE_OUTPUT;
    config.pull_up_en = GPIO_PULLUP_DISABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;

    esp_err_t result = gpio_config(&config);

    if (result != ESP_OK)
    {
        return result;
    }

    led->initialized = true;

    return gpio_set_level(led->pin, 0);
}

esp_err_t led_driver_turn_on(led_driver_t *led)
{
    if (led == NULL || !led->initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

    return gpio_set_level(led->pin, 1);
}

esp_err_t led_driver_turn_off(led_driver_t *led)
{
    if (led == NULL || !led->initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

    return gpio_set_level(led->pin, 0);
}
