#ifndef __PWM_H
#define __PWM_H

#include "main.h"


extern TIM_HandleTypeDef htim3;

void PWM1_Start(void);
void PWM2_Start(void);
void PWM1_SetCompare(uint16_t Compare);
void PWM2_SetCompare(uint16_t Compare);


#endif
