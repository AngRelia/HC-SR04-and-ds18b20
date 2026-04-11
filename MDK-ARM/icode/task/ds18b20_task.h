#ifndef DS18B20_TASK_H
#define DS18B20_TASK_H

#include <stdint.h>
#include <stdbool.h>

// 1. 初始化接口
void DS18B20_TaskInit(void);

// 2. 供外部调用的 API：获取最新温度
// 返回值：true代表数据有效，false代表传感器错误或未就绪
bool DS18B20_GetLatestTemperature(float *out_temp);

#endif // DS18B20_TASK_H