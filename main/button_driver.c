#include "button_driver.h"

/* Setup button pin as input with pull-up */
esp_err_t button_driver_init(button_driver_t *button)
{
    if (button == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    gpio_config_t config = {0};

    config.pin_bit_mask = (1ULL << button->pin);
    config.mode = GPIO_MODE_INPUT;
    config.pull_up_en = GPIO_PULLUP_ENABLE;
    config.pull_down_en = GPIO_PULLDOWN_DISABLE;
    config.intr_type = GPIO_INTR_DISABLE;

    esp_err_t result = gpio_config(&config);

    if (result != ESP_OK)
    {
        return result;
    }

    button->initialized = true;

    return ESP_OK;
}

esp_err_t button_driver_is_pressed(
    button_driver_t *button,
    bool *pressed)
{
    if (button == NULL || pressed == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    if (!button->initialized)
    {
        return ESP_ERR_INVALID_STATE;
    }

    int level = gpio_get_level(button->pin);

    *pressed = (level == 0);   // active-low: LOW means pressed

    return ESP_OK;
}
