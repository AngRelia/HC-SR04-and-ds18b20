#ifndef ENCODER_H
#define ENCODER_H

#include <stdint.h>

void Encoder_Init(void);
void Encoder_Reset(void);
int16_t Encoder_ReadDelta(void);

#endif // ENCODER_H
