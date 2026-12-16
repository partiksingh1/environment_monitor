#ifndef LED_DRIVER_H
#define LED_DRIVER_H

#include "driver/gpio.h"
#include "esp_err.h"
#include <stdbool.h>

typedef struct
{
    gpio_num_t pin;
    bool initialized;
} led_driver_t;

esp_err_t led_driver_init(led_driver_t *led);

esp_err_t led_driver_turn_on(led_driver_t *led);

esp_err_t led_driver_turn_off(led_driver_t *led);

#endif
