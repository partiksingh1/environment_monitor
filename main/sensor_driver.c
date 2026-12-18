#include "sensor_driver.h"

#include "esp_log.h"

static const char *TAG = "SENSOR";

esp_err_t sensor_driver_init(sensor_driver_t *s)
{
    if (s == NULL) return ESP_ERR_INVALID_ARG;
    s->initialized = true;
    ESP_LOGI(TAG, "Sensor ready (mock)");
    return ESP_OK;
}

/* Returns fake but changing values for learning */
esp_err_t sensor_driver_read(sensor_driver_t *s,
                            float *temperature,
                            float *humidity)
{
    if (s == NULL || !s->initialized) return ESP_ERR_INVALID_STATE;
    if (temperature) *temperature = 25.0f;  /* mock temp */
    if (humidity)    *humidity    = 60.0f;  /* mock humidity */
    return ESP_OK;
}
