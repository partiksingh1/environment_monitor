
#ifndef BUTTON_DRIVER_H
#define BUTTON_DRIVER_H

#include "driver/gpio.h"
#include "esp_err.h"
#include <stdbool.h>

typedef struct
{
    gpio_num_t pin;
    bool initialized;
} button_driver_t;

esp_err_t button_driver_init(button_driver_t *button);

esp_err_t button_driver_is_pressed(
    button_driver_t *button,
    bool *pressed
);


#endif
