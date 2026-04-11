#include "Serial.h"
#include "main.h"
#include <stdio.h>
#include <stdarg.h>
#include <string.h>

char Serial_RxPacket[100];
uint8_t Serial_RxFlag;

extern UART_HandleTypeDef huart1;

void Serial_SendByte(uint8_t byte)
{
    HAL_UART_Transmit(&huart1, &byte, 1, HAL_MAX_DELAY);
}

void Serial_SendArray(uint8_t *array, uint16_t length)
{
    HAL_UART_Transmit(&huart1, array, length, HAL_MAX_DELAY);
}

void Serial_SendString(char *str)
{
    HAL_UART_Transmit(&huart1, (uint8_t*)str, strlen(str), HAL_MAX_DELAY);
}

uint32_t Serial_Pow(uint32_t X, uint32_t Y)
{
    uint32_t result = 1;
    while (Y--)
        result *= X;
    return result;
}

void Serial_SendNumber(uint32_t num, uint8_t length)
{
    for (uint8_t i = 0; i < length; i++)
    {
        uint8_t digit = (num / Serial_Pow(10, length - i - 1)) % 10;
        Serial_SendByte(digit + '0');
    }
}

void Serial_Printf(char *format, ...)
{
    char buffer[100];
    va_list args;
    va_start(args, format);
    vsprintf(buffer, format, args);
    va_end(args);
    Serial_SendString(buffer);
}

uint8_t RxByte;

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	static uint8_t RxState = 0;
	static uint8_t pRxPacket = 0;
    if (huart == &huart1)
    {
        if (RxState == 0)
        {
            if (RxByte == '@' && Serial_RxFlag == 0)
            {
                RxState = 1;
                pRxPacket = 0;
            }
        }
        else if (RxState == 1)
        {
            if (RxByte == '\r')
            {
                RxState = 2;
            }
            else
            {
                Serial_RxPacket[pRxPacket++] = RxByte;
            }
        }
        else if (RxState == 2)
        {
            if (RxByte == '\n')
            {
                RxState = 0;
                Serial_RxPacket[pRxPacket] = '\0';
                Serial_RxFlag = 1;
            }
        }

        HAL_UART_Receive_IT(&huart1, &RxByte, 1);  // 继续开启下一次接收
    }
}