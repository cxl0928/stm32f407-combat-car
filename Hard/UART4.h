#ifndef __UART4_H
#define __UART4_H

#include "stm32f4xx.h"

// SBUS????
#define SBUS_HEADER      0x0F
#define SBUS_FOOTER      0x00
#define SBUS_FRAME_SIZE  25
#define SBUS_CHANNELS    16
#define DMA_BUFFER_SIZE  256

// ??????
extern uint16_t sbus_channels[SBUS_CHANNELS];
extern uint8_t sbus_buffer[SBUS_FRAME_SIZE];
extern uint8_t dma_rx_buffer[DMA_BUFFER_SIZE];
extern uint8_t sbus_frame_complete;
extern uint8_t sbus_connected;  
// ????
void Usart3Init(unsigned int uiBaud);
void DMA2_Stream2_Init(void);
void Process_DMA_Data(void);
void Parse_SBUS_Data(void);
void CopeCmdData(unsigned char ucData);
void Serial_SendByte(uint8_t Byte);
void Serial_SendArray(uint8_t *Array, uint16_t Length);
void Serial_SendString(char *String);
//void Serial_Printf(char *format, ...);

#endif
