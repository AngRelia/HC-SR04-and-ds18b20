#include "fan.h"
#include "pwm.h"

void fan_Init(void)
{
	PWM1_Start();
	PWM2_Start();
}

void fan_SetSpeed(int16_t speed)
{
	if (speed>0){
		PWM2_SetCompare(0);
		PWM1_SetCompare(speed);
	}else if (speed<0){
		PWM1_SetCompare(0);
		PWM2_SetCompare(-speed);
	}else if (speed == 0){
		PWM1_SetCompare(0);
		PWM2_SetCompare(0);
	}
}
	