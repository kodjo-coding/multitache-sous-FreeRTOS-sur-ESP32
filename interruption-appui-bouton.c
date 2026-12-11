
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_private/esp_clk.h"

#define LED_GPIO GPIO_NUM_5
#define BTN_GPIO GPIO_NUM_4

static volatile int led_state = 0;  // Variable pour tracker l'état de la LED

static void IRAM_ATTR btn_isr_handler(void *arg)
{
    led_state = !led_state;
    gpio_set_level(LED_GPIO, led_state);
}

void task_button(void *pvParameters)
{
    gpio_config_t led_conf = {
        .pin_bit_mask = (1ULL << LED_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config(&led_conf);
    gpio_set_level(LED_GPIO, 0);

    gpio_config_t btn_conf = {
        .pin_bit_mask = (1ULL << BTN_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE
    };

    gpio_config(&btn_conf);

    gpio_install_isr_service(0);
    gpio_isr_handler_add(BTN_GPIO, btn_isr_handler, NULL);

    printf("Interruption configurée, en attente d'appui...\n");

    while (1)
    {
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}

void task_led(void *pvParameters)
{
    while (1)
    {
        vTaskDelay(1000 / portTICK_PERIOD_MS);
    }
}

void app_main()
{
    xTaskCreate(task_button, "Task_Button", 2048, NULL, 1, NULL);
    xTaskCreate(task_led, "Task_LED", 2048, NULL, 1, NULL);
}
