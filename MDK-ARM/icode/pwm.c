#include "pwm.h"

extern TIM_HandleTypeDef htim3;

void PWM1_Start(void)
{
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
}

void PWM2_Start(void)
{
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2);
}


void PWM1_SetCompare(uint16_t Compare)
{
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, Compare);
}

void PWM2_SetCompare(uint16_t Compare)
{
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, Compare);
}
