
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_private/esp_clk.h"
#include "freertos/semphr.h"
#include "driver/gpio.h"

#define LED_GPIO GPIO_NUM_5
#define BTN_GPIO GPIO_NUM_4

SemaphoreHandle_t sem_button;

void task_button(void *pvParameters)
{
    gpio_config_t btn_conf = {
        .pin_bit_mask = (1ULL << BTN_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config(&btn_conf);

    int last_state = 1;

    while (1)
    {
        int state = gpio_get_level(BTN_GPIO);

        if (state != last_state)
        {
            if (state == 0)  // Appui détecté (front descendant)
            {
                printf("Bouton appuyé - envoi sémaphore\n");

                xSemaphoreGive(sem_button);  // On signale à la tâche LED
            }

            last_state = state;
        }

        vTaskDelay(50 / portTICK_PERIOD_MS);
    }
}

void task_led(void *pvParameters)
{
    gpio_config_t led_conf = {
        .pin_bit_mask = (1ULL << LED_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config(&led_conf);

    while (1)
    {
        // La tâche attend indéfiniment qu'on lui donne le sémaphore
        xSemaphoreTake(sem_button, portMAX_DELAY);

        printf("LED allumée 100ms\n");

        gpio_set_level(LED_GPIO, 1);
        vTaskDelay(100 / portTICK_PERIOD_MS);  // Allumée pendant 100ms
        gpio_set_level(LED_GPIO, 0);

        printf("LED éteinte\n");
    }
}

void app_main()
{
    sem_button = xSemaphoreCreateBinary();

    xTaskCreate(task_button, "Task_Button", 2048, NULL, 1, NULL);
    xTaskCreate(task_led, "Task_LED", 2048, NULL, 1, NULL);
}
