#ifndef __SERIAL_H
#define __SERIAL_H

#include "main.h"

extern char Serial_RxPacket[100];
extern uint8_t Serial_RxFlag;
extern uint8_t RxByte;

void Serial_SendByte(uint8_t byte);
void Serial_SendArray(uint8_t *array, uint16_t length);
void Serial_SendString(char *str);
void Serial_SendNumber(uint32_t num, uint8_t length);
void Serial_Printf(char *format, ...);

#endif
