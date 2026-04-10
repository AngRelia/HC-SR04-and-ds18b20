#ifndef __ONEWIRE_H__
#define __ONEWIRE_H__

#include "main.h"


// 引脚操作宏
#define OneWire_DQ_LOW()   HAL_GPIO_WritePin(ONEWIRE_GPIO_Port,ONEWIRE_Pin, GPIO_PIN_RESET)
#define OneWire_DQ_HIGH()  HAL_GPIO_WritePin(ONEWIRE_GPIO_Port,ONEWIRE_Pin, GPIO_PIN_SET)
#define OneWire_DQ_READ()  HAL_GPIO_ReadPin(ONEWIRE_GPIO_Port,ONEWIRE_Pin)

// 函数声明
unsigned char OneWire_Init(void);
void OneWire_SendBit(unsigned char Bit);
unsigned char OneWire_ReceiveBit(void);
void OneWire_SendByte(unsigned char Byte);
unsigned char OneWire_ReceiveByte(void);

#endif