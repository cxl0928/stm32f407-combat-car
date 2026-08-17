#ifndef __UART_H
#define __UART_H
#include <stm32f4xx.h>

extern char Serial_RxPacket[];
extern uint8_t Serial_RxFlag;
void Serial_Init(void);
void Serial_Analysis(int *array);
uint8_t Serial_GetRxData(void);
void UART1_Printf(char *format, ...);

#endif
