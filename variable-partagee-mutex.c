
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_private/esp_clk.h"
#include "freertos/semphr.h"

volatile uint32_t counter = 0;
SemaphoreHandle_t mutex;

void task1(void *pvParameters)
{
    vTaskDelay(100 / portTICK_PERIOD_MS);

    for (volatile int i = 0; i < 100000000; i++)
    {
        xSemaphoreTake(mutex, portMAX_DELAY);
        counter++;
        xSemaphoreGive(mutex);
    }

    printf("Task 1 terminée, counter = %lu\n", counter);

    vTaskDelete(NULL);
}

void task2(void *pvParameters)
{
    vTaskDelay(100 / portTICK_PERIOD_MS);

    for (volatile int i = 0; i < 100000000; i++)
    {
        xSemaphoreTake(mutex, portMAX_DELAY);
        counter++;
        xSemaphoreGive(mutex);
    }

    printf("Task 2 terminée, counter = %lu\n", counter);

    vTaskDelete(NULL);
}

void app_main()
{
    counter = 0;

    mutex = xSemaphoreCreateMutex();

    xTaskCreate(task1, "Task1", 2048, NULL, 1, NULL);
    xTaskCreate(task2, "Task2", 2048, NULL, 1, NULL);
}
