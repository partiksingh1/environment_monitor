#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"

#include "led_driver.h"
#include "button_driver.h"

static const char *TAG = "MAIN";

void app_main(void)
{
    led_driver_t status_led = {
        .pin = GPIO_NUM_23,
        .initialized = false
    };

    button_driver_t user_button = {
        .pin = GPIO_NUM_18,
        .initialized = false
    };

    ESP_ERROR_CHECK(led_driver_init(&status_led));

    ESP_ERROR_CHECK(button_driver_init(&user_button));

    bool button_pressed = false;

    ESP_LOGI(TAG, "Button-controlled LED started");

    while (1)
    {
        ESP_ERROR_CHECK(
            button_driver_is_pressed(
                &user_button,
                &button_pressed
            )
        );

        if (button_pressed)
        {
            ESP_ERROR_CHECK(led_driver_turn_on(&status_led));
        }
        else
        {
            ESP_ERROR_CHECK(led_driver_turn_off(&status_led));
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
