#include "buzzer_task.h"

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "app_rtos_config.h"
#include "main.h"
#include "hcsr04_task.h"
#include "encoder_task.h"

#define BUZZER_THRESHOLD_MIN_CM       0U
#define BUZZER_THRESHOLD_MAX_CM       60U
#define BUZZER_DEFAULT_THRESHOLD_CM   30U
#define BUZZER_ENCODER_STEP_COUNT     4
#define BUZZER_BEEP_TOGGLE_MS         250U

static TaskHandle_t xBuzzerTaskHandle = NULL;
static SemaphoreHandle_t xBuzzerMutex = NULL;
static uint8_t s_thresholdCm = BUZZER_DEFAULT_THRESHOLD_CM;

static inline void Buzzer_SetOn(void)
{
    HAL_GPIO_WritePin(Buzzer_GPIO_Port, Buzzer_Pin, GPIO_PIN_RESET);
}

static inline void Buzzer_SetOff(void)
{
    HAL_GPIO_WritePin(Buzzer_GPIO_Port, Buzzer_Pin, GPIO_PIN_SET);
}

static void Buzzer_TaskEntry(void *pvParameters)
{
    int32_t encoder_count = 0;
    int32_t last_encoder_count = 0;
    int32_t encoder_accum = 0;
    float distance_cm = 0.0f;
    uint8_t local_threshold = BUZZER_DEFAULT_THRESHOLD_CM;
    bool alarm_active = false;
    TickType_t last_toggle_tick = xTaskGetTickCount();

    (void)pvParameters;

    Buzzer_SetOff();

    while (1)
    {
        if (Encoder_GetCount(&encoder_count))
        {
            int32_t delta_count = encoder_count - last_encoder_count;
            last_encoder_count = encoder_count;
            encoder_accum += delta_count;

            while (encoder_accum >= BUZZER_ENCODER_STEP_COUNT)
            {
                if (local_threshold < BUZZER_THRESHOLD_MAX_CM)
                {
                    local_threshold++;
                }
                encoder_accum -= BUZZER_ENCODER_STEP_COUNT;
            }

            while (encoder_accum <= -BUZZER_ENCODER_STEP_COUNT)
            {
                if (local_threshold > BUZZER_THRESHOLD_MIN_CM)
                {
                    local_threshold--;
                }
                encoder_accum += BUZZER_ENCODER_STEP_COUNT;
            }

            if (xSemaphoreTake(xBuzzerMutex, pdMS_TO_TICKS(10)) == pdTRUE)
            {
                s_thresholdCm = local_threshold;
                xSemaphoreGive(xBuzzerMutex);
            }
        }

        if (HCSR04_GetLatestDistance(&distance_cm) && (distance_cm < (float)local_threshold))
        {
            TickType_t now = xTaskGetTickCount();

            if (!alarm_active)
            {
                alarm_active = true;
                Buzzer_SetOn();
                last_toggle_tick = now;
            }
            else if ((now - last_toggle_tick) >= pdMS_TO_TICKS(BUZZER_BEEP_TOGGLE_MS))
            {
                if (HAL_GPIO_ReadPin(Buzzer_GPIO_Port, Buzzer_Pin) == GPIO_PIN_RESET)
                {
                    Buzzer_SetOff();
                }
                else
                {
                    Buzzer_SetOn();
                }
                last_toggle_tick = now;
            }
        }
        else
        {
            alarm_active = false;
            Buzzer_SetOff();
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

void Buzzer_TaskInit(void)
{
    xBuzzerMutex = xSemaphoreCreateMutex();

    if (xBuzzerMutex != NULL)
    {
        xTaskCreate(Buzzer_TaskEntry,
                    "Buzzer_Task",
                    BUZZER_TASK_STACK_SIZE,
                    NULL,
                    BUZZER_TASK_PRIORITY,
                    &xBuzzerTaskHandle);
    }
}

bool Buzzer_GetThresholdCm(uint8_t *out_cm)
{
    if (out_cm == NULL || xBuzzerMutex == NULL)
    {
        return false;
    }

    if (xSemaphoreTake(xBuzzerMutex, pdMS_TO_TICKS(10)) == pdTRUE)
    {
        *out_cm = s_thresholdCm;
        xSemaphoreGive(xBuzzerMutex);
        return true;
    }

    return false;
}

bool Buzzer_GetThresholdPercent(uint8_t *out_percent)
{
    uint8_t threshold_cm = 0;

    if (out_percent == NULL)
    {
        return false;
    }

    if (!Buzzer_GetThresholdCm(&threshold_cm))
    {
        return false;
    }

    *out_percent = (uint8_t)((threshold_cm * 100U) / BUZZER_THRESHOLD_MAX_CM);
    return true;
}
