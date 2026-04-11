#include "encoder_task.h"

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "app_rtos_config.h"
#include "encoder.h"

static TaskHandle_t xEncoderTaskHandle = NULL;
static SemaphoreHandle_t xEncoderMutex = NULL;
static int32_t s_encoderCount = 0;

static void Encoder_TaskEntry(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(20);

    (void)pvParameters;

    Encoder_Init();
    Encoder_Reset();

    while (1)
    {
        int16_t delta;

        vTaskDelayUntil(&xLastWakeTime, xFrequency);
        delta = Encoder_ReadDelta();

        if (delta != 0)
        {
            if (xSemaphoreTake(xEncoderMutex, pdMS_TO_TICKS(10)) == pdTRUE)
            {
                s_encoderCount += delta;
                xSemaphoreGive(xEncoderMutex);
            }
        }
    }
}

void Encoder_TaskInit(void)
{
    xEncoderMutex = xSemaphoreCreateMutex();

    if (xEncoderMutex != NULL)
    {
        xTaskCreate(Encoder_TaskEntry,
                    "Encoder_Task",
                    ENCODER_TASK_STACK_SIZE,
                    NULL,
                    ENCODER_TASK_PRIORITY,
                    &xEncoderTaskHandle);
    }
}

bool Encoder_GetCount(int32_t *out_count)
{
    bool ok = false;

    if (out_count == NULL || xEncoderMutex == NULL)
    {
        return false;
    }

    if (xSemaphoreTake(xEncoderMutex, pdMS_TO_TICKS(10)) == pdTRUE)
    {
        *out_count = s_encoderCount;
        xSemaphoreGive(xEncoderMutex);
        ok = true;
    }

    return ok;
}
