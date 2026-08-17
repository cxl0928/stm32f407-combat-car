#include <stm32f4xx.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "main.h"
#include "misc.h"
#include "delay.h"
#include "Serial_1.h"

// 全局变量定义
uint16_t sbus_channels[SBUS_CHANNELS] = {0}; // 16个通道数据
uint8_t sbus_buffer[SBUS_FRAME_SIZE] = {0};  // SBUS数据缓冲区
uint8_t dma_rx_buffer[DMA_BUFFER_SIZE] = {0}; // DMA接收缓冲区
uint8_t sbus_index = 0;                      // 缓冲区索引
uint8_t sbus_frame_complete = 0;             // 帧完成标志
uint16_t dma_last_pos = 0;                   // DMA上次处理的位置

/**
  * @brief  DMA2 Stream2初始化 (USART1_RX)
  * @param  无
  * @retval 无
  */
void DMA2_Stream2_Init(void)
{
    DMA_InitTypeDef DMA_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    
    // 使能DMA2时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2, ENABLE);
    
    // DMA2 Stream2 配置 (USART1_RX)
    DMA_DeInit(DMA2_Stream2);
    
    DMA_InitStructure.DMA_Channel = DMA_Channel_4; // USART1_RX对应Channel4
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&USART1->DR;
    DMA_InitStructure.DMA_Memory0BaseAddr = (uint32_t)dma_rx_buffer;
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralToMemory;
    DMA_InitStructure.DMA_BufferSize = DMA_BUFFER_SIZE;
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
    DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;
    DMA_InitStructure.DMA_Priority = DMA_Priority_High;
    DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;
    DMA_InitStructure.DMA_FIFOThreshold = DMA_FIFOThreshold_HalfFull;
    DMA_InitStructure.DMA_MemoryBurst = DMA_MemoryBurst_Single;
    DMA_InitStructure.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;
    
    DMA_Init(DMA2_Stream2, &DMA_InitStructure);
    
    // DMA中断配置
    NVIC_InitStructure.NVIC_IRQChannel = DMA2_Stream2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    // 使能DMA传输完成中断和半传输完成中断
    DMA_ITConfig(DMA2_Stream2, DMA_IT_TC | DMA_IT_HT, ENABLE);
    
    // 使能DMA Stream
    DMA_Cmd(DMA2_Stream2, ENABLE);
}

/**
  * @brief  USART1初始化
  * @param  uiBaud: 波特率
  * @retval 无
  */
void Usart1Init(unsigned int uiBaud)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    
    // 使能USART1和GPIOA时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    
    // 配置PA9为TX引脚，PA10为RX引脚
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9 | GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;      // 复用功能模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;    // 推挽输出
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;      // 上拉
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    
    // 配置GPIO复用功能
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource9, GPIO_AF_USART1);   // PA9作为USART1_TX
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource10, GPIO_AF_USART1);  // PA10作为USART1_RX
    
    // USART1配置 (SBUS协议: 100000波特率, 8E2)
    USART_InitStructure.USART_BaudRate = uiBaud;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_2;      // SBUS使用2个停止位
    USART_InitStructure.USART_Parity = USART_Parity_Even;       // SBUS使用偶校验
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    
    USART_Init(USART1, &USART_InitStructure);
    
    // 初始化DMA
    DMA2_Stream2_Init();
    
    // 使能USART1的DMA接收
    USART_DMACmd(USART1, USART_DMAReq_Rx, ENABLE);
    
    // 使能USART1空闲线路中断
    USART_ITConfig(USART1, USART_IT_IDLE, ENABLE);
    
    // 配置USART1中断
    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    // 使能USART1
    USART_Cmd(USART1, ENABLE);
}

/**
  * @brief  DMA数据处理函数
  * @param  无
  * @retval 无
  */
void Process_DMA_Data(void)
{
    uint16_t current_pos = DMA_BUFFER_SIZE - DMA_GetCurrDataCounter(DMA2_Stream2);
    uint16_t data_len;
    
    if (current_pos != dma_last_pos)
    {
        if (current_pos > dma_last_pos)
        {
            // 处理连续数据
            data_len = current_pos - dma_last_pos;
            for (uint16_t i = 0; i < data_len; i++)
            {
                CopeCmdData(dma_rx_buffer[dma_last_pos + i]);
            }
        }
        else
        {
            // 处理缓冲区环形数据
            data_len = DMA_BUFFER_SIZE - dma_last_pos;
            for (uint16_t i = 0; i < data_len; i++)
            {
                CopeCmdData(dma_rx_buffer[dma_last_pos + i]);
            }
            // 处理从头开始的数据
            for (uint16_t i = 0; i < current_pos; i++)
            {
                CopeCmdData(dma_rx_buffer[i]);
            }
        }
        dma_last_pos = current_pos;
    }
}

/**
  * @brief  SBUS数据解析函数
  * @param  无
  * @retval 无
  */
void Parse_SBUS_Data(void)
{
    if (sbus_frame_complete)
    {
        // 验证帧头和帧尾
        if (sbus_buffer[0] == SBUS_HEADER && sbus_buffer[24] == SBUS_FOOTER)
        {
            // 解析16个通道数据 (每个通道11位)
            sbus_channels[0]  = ((sbus_buffer[1]    | sbus_buffer[2]<<8)                      & 0x07FF);
            sbus_channels[1]  = ((sbus_buffer[2]>>3 | sbus_buffer[3]<<5)                      & 0x07FF);
            sbus_channels[2]  = ((sbus_buffer[3]>>6 | sbus_buffer[4]<<2 | sbus_buffer[5]<<10) & 0x07FF);
            sbus_channels[3]  = ((sbus_buffer[5]>>1 | sbus_buffer[6]<<7)                      & 0x07FF);
            sbus_channels[4]  = ((sbus_buffer[6]>>4 | sbus_buffer[7]<<4)                      & 0x07FF);
            sbus_channels[5]  = ((sbus_buffer[7]>>7 | sbus_buffer[8]<<1 | sbus_buffer[9]<<9)  & 0x07FF);
            sbus_channels[6]  = ((sbus_buffer[9]>>2 | sbus_buffer[10]<<6)                     & 0x07FF);
            sbus_channels[7]  = ((sbus_buffer[10]>>5| sbus_buffer[11]<<3)                     & 0x07FF);
            sbus_channels[8]  = ((sbus_buffer[12]   | sbus_buffer[13]<<8)                     & 0x07FF);
            sbus_channels[9]  = ((sbus_buffer[13]>>3| sbus_buffer[14]<<5)                     & 0x07FF);
            sbus_channels[10] = ((sbus_buffer[14]>>6| sbus_buffer[15]<<2 | sbus_buffer[16]<<10) & 0x07FF);
            sbus_channels[11] = ((sbus_buffer[16]>>1| sbus_buffer[17]<<7)                     & 0x07FF);
            sbus_channels[12] = ((sbus_buffer[17]>>4| sbus_buffer[18]<<4)                     & 0x07FF);
            sbus_channels[13] = ((sbus_buffer[18]>>7| sbus_buffer[19]<<1 | sbus_buffer[20]<<9)  & 0x07FF);
            sbus_channels[14] = ((sbus_buffer[20]>>2| sbus_buffer[21]<<6)                     & 0x07FF);
            sbus_channels[15] = ((sbus_buffer[21]>>5| sbus_buffer[22]<<3)                     & 0x07FF);
            
            // 这里可以添加通道数据处理逻辑
            // 例如：打印通道值或控制其他设备
        }
        
        sbus_frame_complete = 0; // 重置帧完成标志
        sbus_index = 0;          // 重置缓冲区索引
    }
}

/**
  * @brief  处理接收到的SBUS数据
  * @param  ucData: 接收到的数据字节
  * @retval 无
  */
void CopeCmdData(unsigned char ucData)
{
    // SBUS帧检测
    if (sbus_index == 0 && ucData == SBUS_HEADER)
    {
        // 检测到帧头，开始接收
        sbus_buffer[sbus_index++] = ucData;
    }
    else if (sbus_index > 0 && sbus_index < SBUS_FRAME_SIZE)
    {
        // 继续接收数据
        sbus_buffer[sbus_index++] = ucData;
        
        // 检查是否接收完整帧
        if (sbus_index == SBUS_FRAME_SIZE)
        {
            sbus_frame_complete = 1; // 标记帧接收完成
            Parse_SBUS_Data();       // 立即解析数据
        }
    }
    else
    {
        // 数据错误，重置
        sbus_index = 0;
    }
}

/**
  * @brief  串口发送单个字节
  * @param  Byte: 要发送的字节数据
  * @retval 无
  */
void Serial_SendByte(uint8_t Byte)
{
    USART_SendData(USART1, Byte);
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
}

/**
  * @brief  串口发送字节数组
  * @param  Array: 要发送的数组首地址
  * @param  Length: 要发送的数组长度
  * @retval 无
  */
void Serial_SendArray(uint8_t *Array, uint16_t Length)
{
    uint16_t i;
    for (i = 0; i < Length; i++)
    {
        Serial_SendByte(Array[i]);
    }
}

/**
  * @brief  串口发送字符串
  * @param  String: 要发送的字符串首地址
  * @retval 无
  */
void Serial_SendString(char *String)
{
    uint8_t i;
    for (i = 0; String[i] != '\0'; i++)
    {
        Serial_SendByte(String[i]);
    }
}

/**
  * @brief  printf重定向函数
  * @param  ch: 要发送的字符
  * @param  f: 文件指针（未使用）
  * @retval int: 返回发送的字符
  */
int fputc(int ch, FILE *f)
{
    Serial_SendByte(ch);
    return ch;
}

/**
  * @brief  自定义printf格式化输出函数
  * @param  format: 格式化字符串
  * @param  ...: 可变参数列表
  * @retval 无
  */
void Serial_Printf(char *format, ...)
{
    char String[100];
    va_list arg;
    va_start(arg, format);
    vsprintf(String, format, arg);
    va_end(arg);
    Serial_SendString(String);
}

/**
  * @brief  DMA2 Stream2中断处理函数
  * @param  无
  * @retval 无
  */
void DMA2_Stream2_IRQHandler(void)
{
    if (DMA_GetITStatus(DMA2_Stream2, DMA_IT_TCIF2) != RESET)
    {
        DMA_ClearITPendingBit(DMA2_Stream2, DMA_IT_TCIF2);
        Process_DMA_Data();
    }
    
    if (DMA_GetITStatus(DMA2_Stream2, DMA_IT_HTIF2) != RESET)
    {
        DMA_ClearITPendingBit(DMA2_Stream2, DMA_IT_HTIF2);
        Process_DMA_Data();
    }
}

/**
  * @brief  USART1中断处理函数 (处理IDLE中断)
  * @param  无
  * @retval 无
  */
void USART1_IRQHandler(void)
{
    if(USART_GetITStatus(USART1, USART_IT_IDLE) != RESET)
    {
        // 清除IDLE标志 (通过读SR和DR寄存器)
        USART_ReceiveData(USART1);
        
        // 处理DMA接收到的数据
        Process_DMA_Data();
        
        USART_ClearITPendingBit(USART1, USART_IT_IDLE);
    }
}
