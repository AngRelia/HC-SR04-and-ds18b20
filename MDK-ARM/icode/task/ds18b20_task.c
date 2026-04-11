#include "ds18b20_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "app_rtos_config.h"

// 引入你写的底层驱动
#include "DS18B20.h"

/* ==========================================
 * 内部私有资源
 * ========================================== */
static TaskHandle_t xDS18B20TaskHandle = NULL;
static SemaphoreHandle_t xDS18B20Mutex = NULL;

static float s_latestTemperature = 0.0f;
static bool s_isSensorValid = false;

/* ==========================================
 * 核心任务：周期测温
 * ========================================== */
static void DS18B20_TaskEntry(void *pvParameters)
{
    float temp_read;

    while(1)
    {
        // 1. 触发温度转换
        // 【关键保护】进入临界区，禁止任务调度和中断，确保 1-Wire 时序不被打断
        taskENTER_CRITICAL(); 
        DS18B20_ConvertT();
        taskEXIT_CRITICAL();  // 退出临界区

        // 2. 完美的 RTOS 延时：DS18B20 的 12 位分辨率最长需要 750ms 的转换时间
        // 在这 800ms 内，当前任务挂起，完全不占用 CPU！
        vTaskDelay(pdMS_TO_TICKS(800));

        // 3. 读取温度
        // 【关键保护】再次进入临界区，保护读取时序
        taskENTER_CRITICAL();
        temp_read = DS18B20_ReadT();
        taskEXIT_CRITICAL();

        // 4. 数据校验与更新
        if (xSemaphoreTake(xDS18B20Mutex, portMAX_DELAY) == pdTRUE)
        {
            // DS18B20 上电默认值是 85.0，如果一直读出 85 或者超出物理极值，说明通信有问题
            if (temp_read != 85.0f && temp_read > -55.0f && temp_read < 125.0f)
            {
                s_latestTemperature = temp_read;
                s_isSensorValid = true;
            }
            else
            {
                s_isSensorValid = false; // 标记数据失效
            }
            xSemaphoreGive(xDS18B20Mutex);
        }

        // 5. 休息一小会儿再进行下一轮测量（比如每隔 1 秒更新一次温度）
        vTaskDelay(pdMS_TO_TICKS(200));
    }
}

/* ==========================================
 * 外部调用的 API 实现
 * ========================================== */
void DS18B20_TaskInit(void)
{
    // 创建互斥锁保护 float 数据
    xDS18B20Mutex = xSemaphoreCreateMutex();

    if (xDS18B20Mutex != NULL)
    {
        xTaskCreate(DS18B20_TaskEntry, 
                    "DS18B20_Task", 
                    DS18B20_TASK_STACK_SIZE, 
                    NULL, 
                    DS18B20_TASK_PRIORITY, 
                    &xDS18B20TaskHandle);
    }
}

bool DS18B20_GetLatestTemperature(float *out_temp)
{
    if (out_temp == NULL || xDS18B20Mutex == NULL) return false;

    bool valid = false;

    // 尝试获取互斥锁读取数据
    if (xSemaphoreTake(xDS18B20Mutex, pdMS_TO_TICKS(10)) == pdTRUE)
    {
        if (s_isSensorValid)
        {
            *out_temp = s_latestTemperature;
            valid = true;
        }
        xSemaphoreGive(xDS18B20Mutex);
    }
    
    return valid;
}