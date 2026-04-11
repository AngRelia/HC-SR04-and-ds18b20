#ifndef ENCODER_TASK_H
#define ENCODER_TASK_H

#include <stdint.h>
#include <stdbool.h>

void Encoder_TaskInit(void);
bool Encoder_GetCount(int32_t *out_count);

#endif // ENCODER_TASK_H
