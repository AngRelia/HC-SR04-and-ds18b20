#include "hcsr04_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "app_rtos_config.h"
#include "ds18b20_task.h"
#include "tim.h"   // 引入 htim2 和 htim4
#include "main.h"

/* ==========================================
 * 内部私有资源与状态
 * ========================================== */
static TaskHandle_t xHcsr04TaskHandle = NULL;
static QueueHandle_t xHcsr04Queue = NULL;   // 用于 中断 向 任务 传递测量结果
static SemaphoreHandle_t xHcsr04Mutex = NULL; // 用于保护最新距离数据不被多任务读写冲突

typedef enum {
    HCSR04_STATE_IDLE = 0,
    HCSR04_STATE_WAIT_RISING,
    HCSR04_STATE_WAIT_FALLING
} HCSR04_State_t;

static volatile HCSR04_State_t s_state = HCSR04_STATE_IDLE;
static volatile uint16_t s_rise = 0;
static float s_latestDistanceCm = -1.0f; // 缓存最新结果，-1代表没测到

#define HCSR04_FILTER_WINDOW_SIZE       5U
#define HCSR04_DEFAULT_TEMP_C           20.0f
#define HCSR04_MIN_PULSE_US             100U
#define HCSR04_MAX_PULSE_US             25000U  // 约对应 400cm，超出这个范围基本上就是无效数据了
#define HCSR04_MAX_DISPLAY_CM           400.0f

static float s_filterWindow[HCSR04_FILTER_WINDOW_SIZE];
static uint8_t s_filterCount = 0;
static uint8_t s_filterIndex = 0;

static float HCSR04_ConvertUsToCmWithTemp(uint16_t pulse_us, float temp_c)
{
    float sound_speed_mps = 331.0f + 0.6f * temp_c;
    return ((float)pulse_us * sound_speed_mps) / 20000.0f;
}

static float HCSR04_GetMedianFiltered(float sample_cm)
{
    float sorted[HCSR04_FILTER_WINDOW_SIZE];
    uint8_t i;
    uint8_t j;

    s_filterWindow[s_filterIndex] = sample_cm;
    s_filterIndex = (uint8_t)((s_filterIndex + 1U) % HCSR04_FILTER_WINDOW_SIZE);
    if (s_filterCount < HCSR04_FILTER_WINDOW_SIZE)
    {
        s_filterCount++;
    }

    for (i = 0; i < s_filterCount; i++)
    {
        sorted[i] = s_filterWindow[i];
    }

    for (i = 1; i < s_filterCount; i++)
    {
        float key = sorted[i];
        j = i;
        while (j > 0U && sorted[j - 1U] > key)
        {
            sorted[j] = sorted[j - 1U];
            j--;
        }
        sorted[j] = key;
    }

    return sorted[s_filterCount / 2U];
}

static void HCSR04_ResetFilter(void)
{
    s_filterCount = 0;
    s_filterIndex = 0;
}

/* ==========================================
 * 微秒级延时 (保留你原本优秀的硬件延时，仅在触发时耗费 12us，不影响系统)
 * ========================================== */
static void HCSR04_DelayUs(uint16_t us)
{
    __HAL_TIM_SET_COUNTER(&htim4, 0);
    while (__HAL_TIM_GET_COUNTER(&htim4) < us);
}

/* ==========================================
 * 内部函数：触发一次超声波发送
 * ========================================== */
static void HCSR04_Trigger(void)
{
    s_state = HCSR04_STATE_WAIT_RISING;
    
    HAL_GPIO_WritePin(HC_SR04_TRIG_GPIO_Port, HC_SR04_TRIG_Pin, GPIO_PIN_RESET);
    HCSR04_DelayUs(2);
    HAL_GPIO_WritePin(HC_SR04_TRIG_GPIO_Port, HC_SR04_TRIG_Pin, GPIO_PIN_SET);
    HCSR04_DelayUs(10);
    HAL_GPIO_WritePin(HC_SR04_TRIG_GPIO_Port, HC_SR04_TRIG_Pin, GPIO_PIN_RESET);
}

/* ==========================================
 * 核心任务：周期性测距并处理超时
 * ========================================== */
static void HCSR04_TaskEntry(void *pvParameters)
{
    uint16_t pulse_us = 0;
    float temp_c = HCSR04_DEFAULT_TEMP_C;
    float compensated_cm;
    float filtered_cm;

    while(1)
    {
        // 1. 发射超声波
        HCSR04_Trigger();

        // 2. 阻塞等待硬件中断把算好的距离发过来 (完美替代裸机的 s_newDataReady 和 HAL_GetTick 超时)
        // 最多等 50ms。如果 50ms 还没收到，说明前方无障碍物或线掉了
        if (xQueueReceive(xHcsr04Queue, &pulse_us, pdMS_TO_TICKS(50)) == pdPASS)
        {
            if (pulse_us >= HCSR04_MIN_PULSE_US && pulse_us <= HCSR04_MAX_PULSE_US)
            {
                if (!DS18B20_GetLatestTemperature(&temp_c))
                {
                    temp_c = HCSR04_DEFAULT_TEMP_C;
                }

                compensated_cm = HCSR04_ConvertUsToCmWithTemp(pulse_us, temp_c);
                filtered_cm = HCSR04_GetMedianFiltered(compensated_cm);

                // 收到数据，用互斥锁保护并更新到全局变量，供外部读取
                xSemaphoreTake(xHcsr04Mutex, portMAX_DELAY);
                s_latestDistanceCm = filtered_cm;
                xSemaphoreGive(xHcsr04Mutex);
            }
            else if (pulse_us > HCSR04_MAX_PULSE_US)
            {
                // 远距离超上限时，显示为上限值而不是 N/A
                xSemaphoreTake(xHcsr04Mutex, portMAX_DELAY);
                s_latestDistanceCm = HCSR04_MAX_DISPLAY_CM;
                xSemaphoreGive(xHcsr04Mutex);
            }
            else
            {
                xSemaphoreTake(xHcsr04Mutex, portMAX_DELAY);
                s_latestDistanceCm = -1.0f;
                xSemaphoreGive(xHcsr04Mutex);
                HCSR04_ResetFilter();
            }
        }
        else
        {
            // 等待超时了 (防卡死机制)
            s_state = HCSR04_STATE_IDLE;
            __HAL_TIM_SET_CAPTUREPOLARITY(&htim2, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_RISING);
            
            xSemaphoreTake(xHcsr04Mutex, portMAX_DELAY);
            s_latestDistanceCm = -1.0f; // 标记为无效数据
            xSemaphoreGive(xHcsr04Mutex);
            HCSR04_ResetFilter();
        }

        // 3. 延时一段时间再进行下一次测量 (例如 100ms 测一次)
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

/* ==========================================
 * 外部调用的 API
 * ========================================== */
void HCSR04_TaskInit(void)
{
    // 硬件初始化
    HAL_TIM_Base_Start(&htim4);
    HAL_TIM_Base_Start(&htim2);
    __HAL_TIM_SET_CAPTUREPOLARITY(&htim2, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_RISING);
    HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1);

    // RTOS 资源初始化
    xHcsr04Queue = xQueueCreate(HCSR04_QUEUE_LENGTH, sizeof(uint16_t));
    xHcsr04Mutex = xSemaphoreCreateMutex();

    HCSR04_ResetFilter();

    if (xHcsr04Queue != NULL && xHcsr04Mutex != NULL)
    {
        xTaskCreate(HCSR04_TaskEntry, 
                    "HCSR04_Task", 
                    HCSR04_TASK_STACK_SIZE, 
                    NULL, 
                    HCSR04_TASK_PRIORITY, 
                    &xHcsr04TaskHandle);
    }
}

// 供其他模块读取数据，全程安全无痛
bool HCSR04_GetLatestDistance(float *out_distance)
{
    if (out_distance == NULL || xHcsr04Mutex == NULL) return false;

    // 尝试拿锁，最多等 10ms
    if (xSemaphoreTake(xHcsr04Mutex, pdMS_TO_TICKS(10)) == pdTRUE)
    {
        *out_distance = s_latestDistanceCm;
        xSemaphoreGive(xHcsr04Mutex);
        
        // 如果等于 -1 说明上次测量超时了
        return (*out_distance >= 0.0f);
    }
    return false;
}

/* ==========================================
 * 硬件中断回调函数 (ISR)
 * ========================================== */
void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    uint16_t capture;
    uint16_t pulse_us;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE; // FreeRTOS 中断专属唤醒标志

    if ((htim->Instance != TIM2) || (htim->Channel != HAL_TIM_ACTIVE_CHANNEL_1)) return;

    capture = (uint16_t)HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);

    if (s_state == HCSR04_STATE_WAIT_RISING)
    {
        s_rise = capture;
        s_state = HCSR04_STATE_WAIT_FALLING;
        __HAL_TIM_SET_CAPTUREPOLARITY(&htim2, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_FALLING);
    }
    else if (s_state == HCSR04_STATE_WAIT_FALLING)
    {
        if (capture >= s_rise) pulse_us = (uint16_t)(capture - s_rise);
        else pulse_us = (uint16_t)(65536U - s_rise + capture);

        s_state = HCSR04_STATE_IDLE;
        __HAL_TIM_SET_CAPTUREPOLARITY(&htim2, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_RISING);

        // 把原始回波时间塞进队列，任务侧做温度补偿和滤波
        xQueueSendFromISR(xHcsr04Queue, &pulse_us, &xHigherPriorityTaskWoken);

        // 如果接收队列的任务优先级比当前正在被打断的任务高，则立即进行上下文切换
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}