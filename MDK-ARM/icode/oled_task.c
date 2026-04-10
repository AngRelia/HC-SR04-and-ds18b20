#include "oled_task.h"

#include "FreeRTOS.h"
#include "task.h"
#include "app_rtos_config.h"
#include "OLED.h"
#include "hcsr04_task.h"
#include "ds18b20_task.h"

/* ==========================================
 * Internal resources
 * ========================================== */
static TaskHandle_t xOLEDTaskHandle = NULL;

/* ==========================================
 * OLED display task
 * ========================================== */
static void OLED_TaskEntry(void *pvParameters)
{
    float distance_cm = 0.0f;
    float temperature_c = 0.0f;
    BaseType_t distance_ok;
    BaseType_t temperature_ok;

    (void)pvParameters;

    OLED_Init();
    OLED_Clear();

    /* Static labels only need to be drawn once. */
    OLED_ShowString(0, 0, "Distance:", OLED_6X8);
    OLED_ShowString(0, 32, "Temp:", OLED_6X8);
    OLED_Update();

    while (1)
    {
        distance_ok = HCSR04_GetLatestDistance(&distance_cm) ? pdTRUE : pdFALSE;
        temperature_ok = DS18B20_GetLatestTemperature(&temperature_c) ? pdTRUE : pdFALSE;

        /* Update value areas only to reduce visible flicker. */
        OLED_ClearArea(0, 12, 128, 16);
        OLED_ClearArea(0, 44, 128, 16);

        if (distance_ok == pdTRUE)
        {
            OLED_Printf(0, 12, OLED_6X8, "%.1f cm", distance_cm);
        }
        else
        {
            OLED_ShowString(0, 12, "N/A", OLED_6X8);
        }

        if (temperature_ok == pdTRUE)
        {
            OLED_Printf(0, 44, OLED_6X8, "%.1f C", temperature_c);
        }
        else
        {
            OLED_ShowString(0, 44, "N/A", OLED_6X8);
        }

        OLED_Update();
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

void OLED_TaskInit(void)
{
    xTaskCreate(OLED_TaskEntry,
                "OLED_Task",
                OLED_TASK_STACK_SIZE,
                NULL,
                OLED_TASK_PRIORITY,
                &xOLEDTaskHandle);
}
