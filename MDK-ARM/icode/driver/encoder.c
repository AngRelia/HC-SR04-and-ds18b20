#include "encoder.h"

#include "tim.h"

static uint16_t s_lastCounter = 0;

void Encoder_Init(void)
{
    HAL_TIM_Encoder_Start(&htim1, TIM_CHANNEL_ALL);
    s_lastCounter = (uint16_t)__HAL_TIM_GET_COUNTER(&htim1);
}

void Encoder_Reset(void)
{
    __HAL_TIM_SET_COUNTER(&htim1, 0);
    s_lastCounter = 0;
}

int16_t Encoder_ReadDelta(void)
{
    uint16_t current = (uint16_t)__HAL_TIM_GET_COUNTER(&htim1);
    int16_t delta = (int16_t)(current - s_lastCounter);
    s_lastCounter = current;
    return delta;
}
