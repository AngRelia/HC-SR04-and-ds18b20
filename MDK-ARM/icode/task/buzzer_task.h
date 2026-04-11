#ifndef BUZZER_TASK_H
#define BUZZER_TASK_H

#include <stdint.h>
#include <stdbool.h>

void Buzzer_TaskInit(void);
bool Buzzer_GetThresholdCm(uint8_t *out_cm);
bool Buzzer_GetThresholdPercent(uint8_t *out_percent);

#endif // BUZZER_TASK_H
