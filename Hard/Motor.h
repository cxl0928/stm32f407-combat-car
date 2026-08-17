#ifndef __Motor_H
#define __Motor_H
#include <stm32f4xx.h>
void AinBin_Init(void);
void A_PWM(int16_t compare);
void B_PWM(int16_t compare);
void Ain(uint8_t BitValue);
void Bin(uint8_t BitValue);
//void Motor_Control(int16_t motor_a_speed, int16_t motor_b_speed);
//void Motor_Control2(int16_t motor_a_speed, int16_t motor_b_speed);
void Attack(int16_t motor_attack_speed);
void Motor(int16_t motor_a_speed, int16_t motor_b_speed);//两驱
#endif
