#ifndef SENSOR_DRIVER_H
#define SENSOR_DRIVER_H

#include <stdbool.h>
#include "esp_err.h"

/* Simple mock sensor for learning */
typedef struct
{
    bool initialized;
} sensor_driver_t;

esp_err_t sensor_driver_init(sensor_driver_t *s);   /* init sensor */
esp_err_t sensor_driver_read(sensor_driver_t *s,   /* read values */
                            float *temperature,
                            float *humidity);

#endif
