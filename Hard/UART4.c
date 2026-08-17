#include <stm32f4xx.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "main.h"
#include "misc.h"
#include "delay.h"
#include "Serial_1.h"

// ??????
uint16_t sbus_channels[SBUS_CHANNELS] = {0}; // 16?????
uint8_t sbus_buffer[SBUS_FRAME_SIZE] = {0};  // SBUS?????
uint8_t dma_rx_buffer[DMA_BUFFER_SIZE] = {0}; // DMA?????
uint8_t sbus_index = 0;                      // ?????
uint8_t sbus_frame_complete = 0;             // ?????
uint16_t dma_last_pos = 0;                   // DMA???????
uint8_t sbus_connected = 0;
/**
  * @brief  DMA1 Stream1??? (USART3_RX)
  * @param  ?
  * @retval ?
  */
void DMA1_Stream1_Init(void)
{
    DMA_InitTypeDef DMA_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    
    // ??DMA1??
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1, ENABLE);
    
    // DMA1 Stream1 ?? (USART3_RX)
    DMA_DeInit(DMA1_Stream1);
    
    DMA_InitStructure.DMA_Channel = DMA_Channel_4; // USART3_RX??Channel4
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&USART3->DR;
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
    
    DMA_Init(DMA1_Stream1, &DMA_InitStructure);
    
    // DMA????
    NVIC_InitStructure.NVIC_IRQChannel = DMA1_Stream1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    // ??DMA??????????????
    DMA_ITConfig(DMA1_Stream1, DMA_IT_TC | DMA_IT_HT, ENABLE);
    
    // ??DMA Stream
    DMA_Cmd(DMA1_Stream1, ENABLE);
}

/**
  * @brief  USART3??? (PC10?TX, PC11?RX)
  * @param  uiBaud: ???
  * @retval ?
  */
void Usart3Init(unsigned int uiBaud)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    
    // ??USART3?GPIOC??
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
    
    // ??PC10?TX??,PC11?RX??
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;      // ??????
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;    // ????
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;      // ??
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    
    // ??GPIO????
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource10, GPIO_AF_USART3);   // PC10??USART3_TX
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource11, GPIO_AF_USART3);   // PC11??USART3_RX
    
    // USART3?? (SBUS??: 100000???, 8E2)
    USART_InitStructure.USART_BaudRate = uiBaud;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_2;      // SBUS??2????
    USART_InitStructure.USART_Parity = USART_Parity_Even;       // SBUS?????
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    
    USART_Init(USART3, &USART_InitStructure);
    
    // ???DMA
    DMA1_Stream1_Init();
    
    // ??USART3?DMA??
    USART_DMACmd(USART3, USART_DMAReq_Rx, ENABLE);
    
    // ??USART3??????
    USART_ITConfig(USART3, USART_IT_IDLE, ENABLE);
    
    // ??USART3??
    NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
    // ??USART3
    USART_Cmd(USART3, ENABLE);
}

/**
  * @brief  DMA??????
  * @param  ?
  * @retval ?
  */
void Process_DMA_Data(void)
{
    uint16_t current_pos = DMA_BUFFER_SIZE - DMA_GetCurrDataCounter(DMA1_Stream1);
    uint16_t data_len;
    
    if (current_pos != dma_last_pos)
    {
        if (current_pos > dma_last_pos)
        {
            // ??????
            data_len = current_pos - dma_last_pos;
            for (uint16_t i = 0; i < data_len; i++)
            {
                CopeCmdData(dma_rx_buffer[dma_last_pos + i]);
            }
        }
        else
        {
            // ?????????
            data_len = DMA_BUFFER_SIZE - dma_last_pos;
            for (uint16_t i = 0; i < data_len; i++)
            {
                CopeCmdData(dma_rx_buffer[dma_last_pos + i]);
            }
            // ?????????
            for (uint16_t i = 0; i < current_pos; i++)
            {
                CopeCmdData(dma_rx_buffer[i]);
            }
        }
        dma_last_pos = current_pos;
    }
}

/**
  * @brief  SBUS??????
  * @param  ?
  * @retval ?
  */
void Parse_SBUS_Data(void)
{
    if (sbus_frame_complete)
    {
        // ???????
        if (sbus_buffer[0] == SBUS_HEADER && sbus_buffer[24] == SBUS_FOOTER)
        {
            // ??16????? (????11?)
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
            
            // ??????????????
            // ??:???????????? 
					  uint8_t signal_lost = (sbus_buffer[23] >> 2) & 0x01; // 右移 2 位，与 0x01 取该位值
            if (signal_lost == 0)
            {
                sbus_connected = 1; // 第 2 位为 0 → 信号正常 → 手柄已连接
            }
            else
            {
                sbus_connected = 0; // 第 2 位为 1 → 信号丢失 → 手柄断连
            }
        }
       
        sbus_frame_complete = 0; // ???????
        sbus_index = 0;          // ???????
    }
}

/**
  * @brief  ??????SBUS??
  * @param  ucData: ????????
  * @retval ?
  */
void CopeCmdData(unsigned char ucData)
{
    // SBUS???
    if (sbus_index == 0 && ucData == SBUS_HEADER)
    {
        // ?????,????
        sbus_buffer[sbus_index++] = ucData;
    }
    else if (sbus_index > 0 && sbus_index < SBUS_FRAME_SIZE)
    {
        // ??????
        sbus_buffer[sbus_index++] = ucData;
        
        // ?????????
        if (sbus_index == SBUS_FRAME_SIZE)
        {
            sbus_frame_complete = 1; // ???????
            Parse_SBUS_Data();       // ??????
        }
    }
    else
    {
        // ????,??
        sbus_index = 0;
    }
}

/**
  * @brief  ????????
  * @param  Byte: ????????
  * @retval ?
  */
void Serial_SendByte(uint8_t Byte)
{
    USART_SendData(USART3, Byte);
    while (USART_GetFlagStatus(USART3, USART_FLAG_TXE) == RESET);
}

/**
  * @brief  ????????
  * @param  Array: ?????????
  * @param  Length: ????????
  * @retval ?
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
  * @brief  ???????
  * @param  String: ??????????
  * @retval ?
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
  * @brief  printf?????
  * @param  ch: ??????
  * @param  f: ????(???)
  * @retval int: ???????
  */
int fputc(int ch, FILE *f)
{
    Serial_SendByte(ch);
    return ch;
}

/**
  * @brief  ???printf???????
  * @param  format: ??????
  * @param  ...: ??????
  * @retval ?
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
  * @brief  DMA1 Stream1??????
  * @param  ?
  * @retval ?
  */
void DMA1_Stream1_IRQHandler(void)
{
    if (DMA_GetITStatus(DMA1_Stream1, DMA_IT_TCIF1) != RESET)
    {
        DMA_ClearITPendingBit(DMA1_Stream1, DMA_IT_TCIF1);
        Process_DMA_Data();
    }
    
    if (DMA_GetITStatus(DMA1_Stream1, DMA_IT_HTIF1) != RESET)
    {
        DMA_ClearITPendingBit(DMA1_Stream1, DMA_IT_HTIF1);
        Process_DMA_Data();
    }
}

/**
  * @brief  USART3?????? (??IDLE??)
  * @param  ?
  * @retval ?
  */
void USART3_IRQHandler(void)
{
    if(USART_GetITStatus(USART3, USART_IT_IDLE) != RESET)
    {
        // ??IDLE?? (???SR?DR???)
        USART_ReceiveData(USART3);
        
        // ??DMA??????
        Process_DMA_Data();
        
        USART_ClearITPendingBit(USART3, USART_IT_IDLE);
    }
}
