
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "esp_private/esp_clk.h"

#define LED_GPIO GPIO_NUM_5
#define BTN_GPIO GPIO_NUM_4

SemaphoreHandle_t sem_isr;  // Sémaphore entre ISR et tâche bouton
QueueHandle_t queue_count;  // Queue entre tâche bouton et tâche LED

static void IRAM_ATTR btn_isr_handler(void *arg)
{
    BaseType_t higher_priority_task_woken = pdFALSE;

    // Version ISR-safe du xSemaphoreGive
    xSemaphoreGiveFromISR(sem_isr, &higher_priority_task_woken);

    // Si une tâche de priorité plus haute a été réveillée,
    // on force un context switch
    portYIELD_FROM_ISR(higher_priority_task_woken);
}

void task_button(void *pvParameters)
{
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

    while (1)
    {
        // Attente du premier appui pour démarrer le comptage
        xSemaphoreTake(sem_isr, portMAX_DELAY);

        printf("Premier appui détecté, comptage pendant 1s...\n");

        int count = 1;  // On compte le premier appui
        TickType_t start = xTaskGetTickCount();

        // On compte tous les appuis suivants pendant 1 seconde
        while ((xTaskGetTickCount() - start) < pdMS_TO_TICKS(1000))
        {
            // Attente d'un appui avec timeout pour ne pas dépasser 1s
            TickType_t elapsed = xTaskGetTickCount() - start;
            TickType_t remaining = pdMS_TO_TICKS(1000) - elapsed;

            if (xSemaphoreTake(sem_isr, remaining) == pdTRUE)
            {
                count++;
            }
        }

        printf("Nombre d'appuis en 1s : %d\n", count);

        // Envoi du compteur à la tâche LED via la queue
        xQueueSend(queue_count, &count, portMAX_DELAY);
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
    gpio_set_level(LED_GPIO, 0);

    int count = 0;

    while (1)
    {
        // Attente du nombre de clignotements à effectuer
        xQueueReceive(queue_count, &count, portMAX_DELAY);

        printf("Clignotement %d fois en 1s\n", count);

        // Calcul du délai pour faire 'count' clignotements en 1s
        // Chaque clignotement = 1 allumage + 1 extinction
        int delay_ms = 1000 / (count * 2);

        for (int i = 0; i < count; i++)
        {
            gpio_set_level(LED_GPIO, 1);
            vTaskDelay(pdMS_TO_TICKS(delay_ms));

            gpio_set_level(LED_GPIO, 0);
            vTaskDelay(pdMS_TO_TICKS(delay_ms));
        }
    }
}

void app_main()
{
    sem_isr = xSemaphoreCreateBinary();

    queue_count = xQueueCreate(5, sizeof(int));  // Queue de 5 éléments de type int

    xTaskCreate(task_button, "Task_Button", 2048, NULL, 1, NULL);
    xTaskCreate(task_led, "Task_LED", 2048, NULL, 1, NULL);
}
