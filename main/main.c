#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"

#include "led_driver.h"
#include "button_driver.h"
#include "sensor_driver.h"

#define LED_GPIO    GPIO_NUM_23
#define BUTTON_GPIO GPIO_NUM_18

static const char *TAG = "MAIN";

void app_main(void)
{
    /* Create driver objects */
    led_driver_t status_led = { .pin = LED_GPIO, .initialized = false };
    button_driver_t user_button = { .pin = BUTTON_GPIO, .initialized = false };
    sensor_driver_t env_sensor = { .initialized = false };

    /* Init drivers */
    ESP_ERROR_CHECK(led_driver_init(&status_led));
    ESP_ERROR_CHECK(button_driver_init(&user_button));
    ESP_ERROR_CHECK(sensor_driver_init(&env_sensor));

    bool led_state = false;    /* LED on/off */
    bool last_pressed = false; /* last button state */

    ESP_LOGI(TAG, "Environment monitor started");

    while (1)
    {
        /* Read button and toggle LED on press */
        bool pressed = false;
        button_driver_is_pressed(&user_button, &pressed);

        if (pressed && !last_pressed)
        {
            led_state = !led_state;
            if (led_state) led_driver_turn_on(&status_led);
            else           led_driver_turn_off(&status_led);
        }
        last_pressed = pressed;

        /* Read and log sensor every loop */
        float temp = 0, hum = 0;
        sensor_driver_read(&env_sensor, &temp, &hum);
        ESP_LOGI(TAG, "Temp: %.1f C  Hum: %.1f %%", temp, hum);

        vTaskDelay(pdMS_TO_TICKS(1000)); /* wait 1 sec */
    }
}
