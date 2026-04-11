#include "key_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "app_rtos_config.h"
#include "main.h"  // 包含 CubeMX 生成的引脚宏定义 (KEY_1_GPIO_Port 等)

/* ==========================================
 * 内部私有资源
 * ========================================== */
static TaskHandle_t xKeyTaskHandle = NULL;
static QueueHandle_t xKeyQueue = NULL;

/* 内部私有函数：获取硬件电平状态 */
static uint8_t Key_GetState(void)
{
    if (HAL_GPIO_ReadPin(KEY_1_GPIO_Port, KEY_1_Pin) == GPIO_PIN_RESET) return 1;
    if (HAL_GPIO_ReadPin(KEY_2_GPIO_Port, KEY_2_Pin) == GPIO_PIN_RESET) return 2;
    return 0;
}

/* ==========================================
 * 内部按键扫描任务
 * ========================================== */
static void Key_TaskEntry(void *pvParameters)
{
    uint8_t CurrState = 0;
    uint8_t PrevState = 0;

	TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(20);
	
    while(1)
    {
        // 核心改变：用操作系统的绝对延时完美替代裸机的 1ms 定时器 Count++
        // 延时 20ms，此期间任务挂起，CPU 可以去执行其他任务 (比如 OLED刷新、传感器读取)
         vTaskDelayUntil(&xLastWakeTime, xFrequency);

        PrevState = CurrState;
        CurrState = Key_GetState();

        // 状态机：松手时触发 (CurrState == 0 说明全松开了，PrevState != 0 说明之前按过)
        if (CurrState == 0 && PrevState != 0)
        {
            uint8_t key_pressed = PrevState;
            
            // 将按键值发送到队列中 (超时时间设为0，如果队列满了就丢弃当前按键)
            if (xKeyQueue != NULL) {
                xQueueSend(xKeyQueue, &key_pressed, 0);
            }
        }
    }
}

/* ==========================================
 * 外部调用的 API 实现
 * ========================================== */

// 1. 初始化按键模块
void Key_TaskInit(void)
{
    // 创建消息队列：长度为 KEY_QUEUE_LENGTH，每个消息大小为 1 个字节 (uint8_t)
    xKeyQueue = xQueueCreate(KEY_QUEUE_LENGTH, sizeof(uint8_t));
    
    if (xKeyQueue != NULL)
    {
        // 创建按键扫描任务
        xTaskCreate(Key_TaskEntry, 
                    "KeyTask", 
                    KEY_TASK_STACK_SIZE, 
                    NULL, 
                    KEY_TASK_PRIORITY, 
                    &xKeyTaskHandle);
    }
}

// 2. 其他任务获取按键值 (完美封装了 RTOS 的 Queue 细节)
bool Key_GetValue(uint8_t *out_key, uint32_t timeout_ms)
{
    if (xKeyQueue == NULL || out_key == NULL) {
        return false;
    }
    
    // 如果队列里有数据，就能读出返回 true；如果超时没按键，就返回 false
    if (xQueueReceive(xKeyQueue, out_key, pdMS_TO_TICKS(timeout_ms)) == pdPASS) {
        return true;
    }
    
    return false;
}