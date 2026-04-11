#include "hcsr04_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "app_rtos_config.h"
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
    float temp_distance;

    while(1)
    {
        // 1. 发射超声波
        HCSR04_Trigger();

        // 2. 阻塞等待硬件中断把算好的距离发过来 (完美替代裸机的 s_newDataReady 和 HAL_GetTick 超时)
        // 最多等 50ms。如果 50ms 还没收到，说明前方无障碍物或线掉了
        if (xQueueReceive(xHcsr04Queue, &temp_distance, pdMS_TO_TICKS(50)) == pdPASS)
        {
            // 收到数据，用互斥锁保护并更新到全局变量，供外部读取
            xSemaphoreTake(xHcsr04Mutex, portMAX_DELAY);
            s_latestDistanceCm = temp_distance;
            xSemaphoreGive(xHcsr04Mutex);
        }
        else
        {
            // 等待超时了 (防卡死机制)
            s_state = HCSR04_STATE_IDLE;
            __HAL_TIM_SET_CAPTUREPOLARITY(&htim2, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_RISING);
            
            xSemaphoreTake(xHcsr04Mutex, portMAX_DELAY);
            s_latestDistanceCm = -1.0f; // 标记为无效数据
            xSemaphoreGive(xHcsr04Mutex);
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
    xHcsr04Queue = xQueueCreate(HCSR04_QUEUE_LENGTH, sizeof(float));
    xHcsr04Mutex = xSemaphoreCreateMutex();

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
    float calculated_distance;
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

        calculated_distance = (float)pulse_us / 58.0f;
        s_state = HCSR04_STATE_IDLE;
        __HAL_TIM_SET_CAPTUREPOLARITY(&htim2, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_RISING);

        // 核心改变：把算好的结果塞进队列，通知测距任务起来干活
        xQueueSendFromISR(xHcsr04Queue, &calculated_distance, &xHigherPriorityTaskWoken);

        // 如果接收队列的任务优先级比当前正在被打断的任务高，则立即进行上下文切换
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}