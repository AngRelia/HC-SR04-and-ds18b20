#ifndef HCSR04_TASK_H
#define HCSR04_TASK_H

#include <stdint.h>
#include <stdbool.h>

// 1. 初始化接口
void HCSR04_TaskInit(void);

// 2. 供外部其他业务任务调用的 API：获取最新距离
// 返回值: true代表获取成功，false代表传感器异常或断开
bool HCSR04_GetLatestDistance(float *out_distance);

#endif // HCSR04_TASK_H