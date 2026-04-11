#ifndef KEY_TASK_H
#define KEY_TASK_H

#include <stdint.h>
#include <stdbool.h>

/* 定义按键的键值枚举 (可选，比纯数字更规范) */
typedef enum {
    KEY_NONE = 0,
    KEY_1_PRESSED = 1,
    KEY_2_PRESSED = 2,
} KeyValue_t;

// 1. 模块初始化接口 (供 freertos.c 中的 MX_FREERTOS_Init 调用)
void Key_TaskInit(void);

// 2. 供其他业务任务调用的 API：获取按键值
// 参数 timeout_ms: 0代表不等待(非阻塞)，portMAX_DELAY代表死等(阻塞)
bool Key_GetValue(uint8_t *out_key, uint32_t timeout_ms);

#endif // KEY_TASK_H