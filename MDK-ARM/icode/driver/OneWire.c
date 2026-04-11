#include "OneWire.h"

// 声明外部延时函数
extern void delay_us(uint32_t us);

/**
  * @brief  单总线初始化
  * @param  无
  * @retval 从机响应位，0为响应，1为未响应
  */
// 修改 OneWire_Init 函数，添加模式切换：
unsigned char OneWire_Init(void)
{
    unsigned char AckBit;
    
    // 设置为输出模式
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = ONEWIRE_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(ONEWIRE_GPIO_Port, &GPIO_InitStruct);
    
    OneWire_DQ_HIGH();
    delay_us(10);
    OneWire_DQ_LOW();
    delay_us(500);          // 延时500us
    OneWire_DQ_HIGH();
    
    // 切换为输入模式读取应答
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(ONEWIRE_GPIO_Port, &GPIO_InitStruct);
    
    delay_us(70);           // 延时70us
    
    AckBit = OneWire_DQ_READ();
    delay_us(500);          // 延时500us
    
    // 恢复为输出模式
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
    HAL_GPIO_Init(ONEWIRE_GPIO_Port, &GPIO_InitStruct);
    OneWire_DQ_HIGH();
    
    return AckBit;
}
/**
  * @brief  单总线发送一位
  * @param  Bit 要发送的位
  * @retval 无
  */
void OneWire_SendBit(unsigned char Bit)
{
    OneWire_DQ_LOW();
    delay_us(10);           // 延时10us
    
    if(Bit)
    {
        OneWire_DQ_HIGH();
    }
    
    delay_us(50);           // 延时50us
    OneWire_DQ_HIGH();
}

/**
  * @brief  单总线接收一位
  * @param  无
  * @retval 读取的位
  */
unsigned char OneWire_ReceiveBit(void)
{
    unsigned char Bit;
    
    OneWire_DQ_LOW();
    delay_us(5);            // 延时5us
    OneWire_DQ_HIGH();
    delay_us(5);            // 延时5us
    
    Bit = OneWire_DQ_READ();
    delay_us(50);           // 延时50us
    
    return Bit;
}

/**
  * @brief  单总线发送一个字节
  * @param  Byte 要发送的字节
  * @retval 无
  */
void OneWire_SendByte(unsigned char Byte)
{
    unsigned char i;
    for(i = 0; i < 8; i++)
    {
        OneWire_SendBit(Byte & (0x01 << i));
    }
}

/**
  * @brief  单总线接收一个字节
  * @param  无
  * @retval 接收的一个字节
  */
unsigned char OneWire_ReceiveByte(void)
{
    unsigned char i;
    unsigned char Byte = 0x00;
    
    for(i = 0; i < 8; i++)
    {
        if(OneWire_ReceiveBit())
        {
            Byte |= (0x01 << i);
        }
    }
    return Byte;
}