#ifndef __ENCODER_H
#define __ENCODER_H
#include <stm32f4xx.h>

void TIM3_Encoder_Init(void);
void Timer_Init(void);
int16_t Encoder_Get_1(void);
int16_t Encoder_Get_2(void);
int16_t Encoder_Get_3(void);
int16_t Encoder_Get_4(void);
#endif
