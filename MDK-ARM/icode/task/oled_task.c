#include "oled_task.h"

#include "FreeRTOS.h"
#include "task.h"
#include "app_rtos_config.h"
#include "OLED.h"
#include "hcsr04_task.h"
#include "ds18b20_task.h"
#include "encoder_task.h"
#include "buzzer_task.h"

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
    int32_t encoder_count = 0;
    uint8_t threshold_cm = 30;
    uint8_t threshold_percent = 50;
    BaseType_t distance_ok;
    BaseType_t temperature_ok;
    BaseType_t count_ok;
    BaseType_t threshold_ok;

    (void)pvParameters;

    OLED_Init();
    OLED_Clear();

    while (1)
    {
        distance_ok = HCSR04_GetLatestDistance(&distance_cm) ? pdTRUE : pdFALSE;
        temperature_ok = DS18B20_GetLatestTemperature(&temperature_c) ? pdTRUE : pdFALSE;
        count_ok = Encoder_GetCount(&encoder_count) ? pdTRUE : pdFALSE;
        threshold_ok = Buzzer_GetThresholdCm(&threshold_cm) ? pdTRUE : pdFALSE;
        if (threshold_ok == pdTRUE)
        {
            if (!Buzzer_GetThresholdPercent(&threshold_percent))
            {
                threshold_percent = (uint8_t)((threshold_cm * 100U) / 60U);
            }
        }

        OLED_ClearArea(0, 0, 128, 16);
        OLED_ClearArea(0, 16, 128, 16);
        OLED_ClearArea(0, 32, 128, 16);
        OLED_ClearArea(0, 48, 128, 16);

        if (distance_ok == pdTRUE)
        {
            OLED_Printf(0, 0, OLED_8X16, "D:%5.1fcm", distance_cm);
        }
        else
        {
            OLED_ShowString(0, 0, "D:N/A cm", OLED_8X16);
        }

        if (temperature_ok == pdTRUE)
        {
            OLED_Printf(0, 16, OLED_8X16, "T:%5.1fC", temperature_c);
        }
        else
        {
            OLED_ShowString(0, 16, "T:N/A C", OLED_8X16);
        }

        if (count_ok == pdTRUE)
        {
            OLED_Printf(0, 32, OLED_8X16, "C:%7ld", encoder_count);
        }
        else
        {
            OLED_ShowString(0, 32, "C:N/A", OLED_8X16);
        }

        if (threshold_ok == pdTRUE)
        {
            uint8_t bar_fill_width = (uint8_t)((126U * threshold_cm) / 60U);

            OLED_Printf(0, 48, OLED_6X8, "SET:%2ucm %3u%%", threshold_cm, threshold_percent);
            OLED_DrawRectangle(0, 56, 128, 8, OLED_UNFILLED);
            if (bar_fill_width > 0)
            {
                OLED_DrawRectangle(1, 57, bar_fill_width, 6, OLED_FILLED);
            }
        }
        else
        {
            OLED_ShowString(0, 48, "SET:N/A", OLED_6X8);
            OLED_DrawRectangle(0, 56, 128, 8, OLED_UNFILLED);
        }

        OLED_Update();
        vTaskDelay(pdMS_TO_TICKS(80));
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
