#include <stm32f4xx.h>
#include "main.h"

//void Motor_Control(int16_t motor_a_speed, int16_t motor_b_speed);
void Motor(int16_t motor_a_speed, int16_t motor_b_speed);

void AinBin_Init(void)
{		
	GPIO_InitTypeDef GPIO_InitStructure; 
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
	
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;   
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;  
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;	
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz; 
	
//	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7|GPIO_Pin_8|GPIO_Pin_9|GPIO_Pin_10|GPIO_Pin_11|GPIO_Pin_12|GPIO_Pin_13|GPIO_Pin_14;
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7|GPIO_Pin_9|GPIO_Pin_11|GPIO_Pin_13|GPIO_Pin_14;
	GPIO_Init(GPIOE, &GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
	GPIO_Init(GPIOC, &GPIO_InitStructure);
	

	Motor(0,0);
}


void Motor(int16_t motor_a_speed, int16_t motor_b_speed)//两驱
{
	// 限制速度范围
	if (motor_a_speed > 1000) motor_a_speed = 1000;
	if (motor_a_speed < -1000) motor_a_speed = -1000;
	if (motor_b_speed > 1000) motor_b_speed = 1000;
	if (motor_b_speed < -1000) motor_b_speed = -1000;
	
	// 控制电机左上角
	if (motor_a_speed > 0) 
    {
		// 电机A正转
		GPIO_SetBits(GPIOE, GPIO_Pin_11);		// AIN1 = 1
		GPIO_ResetBits(GPIOE, GPIO_Pin_9);		// AIN2 = 0
		PWM_SetCompare2(motor_a_speed);		// 设置PWM占空比
	} 
    else if (motor_a_speed < 0) 
    {
		// 电机A反转
		GPIO_ResetBits(GPIOE, GPIO_Pin_11);		// AIN1 = 0
		GPIO_SetBits(GPIOE, GPIO_Pin_9);		// AIN2 = 1
		PWM_SetCompare2(-motor_a_speed);		// 设置PWM占空比
	} 
    else 
    {
		// 电机A停止
		GPIO_ResetBits(GPIOE, GPIO_Pin_11);		// AIN1 = 0
		GPIO_ResetBits(GPIOE, GPIO_Pin_9);		// AIN2 = 0
		PWM_SetCompare2(0);					// PWM = 0
	}
	
	// 控制电机右上角
	if (motor_b_speed > 0) 
    {
		// 电机B正转（由于接线问题，使用反转逻辑）
		GPIO_ResetBits(GPIOC, GPIO_Pin_4);		// BIN1 = 0
		GPIO_SetBits(GPIOE, GPIO_Pin_7);		// BIN2 = 1
		PWM_SetCompare1(motor_b_speed);		// 设置PWM占空比
	} 
    else if (motor_b_speed < 0) 
    {
		// 电机B反转（由于接线问题，使用正转逻辑）
		GPIO_SetBits(GPIOC, GPIO_Pin_4);		// BIN1 = 1
		GPIO_ResetBits(GPIOE, GPIO_Pin_7);		// BIN2 = 0
		PWM_SetCompare1(-motor_b_speed);		// 设置PWM占空比
	} 
    else 
    {
		// 电机B停止
		GPIO_ResetBits(GPIOC, GPIO_Pin_4);		// BIN1 = 0
		GPIO_ResetBits(GPIOE, GPIO_Pin_7);		// BIN2 = 0
		PWM_SetCompare1(0);					// PWM = 0
	}
}


void Attack(int16_t motor_attack_speed)
{
		if (motor_attack_speed > 0) 
    {
		// 电机B正转（由于接线问题，使用反转逻辑）
		GPIO_SetBits(GPIOE, GPIO_Pin_14);		// BIN1 = 0
		GPIO_SetBits(GPIOE, GPIO_Pin_13);		// BIN2 = 1
		PWM_SetCompare5(motor_attack_speed);		// 设置PWM占空比
	} 
    else if (motor_attack_speed < 0) 
    {
		// 电机B反转（由于接线问题，使用正转逻辑）
		GPIO_SetBits(GPIOE, GPIO_Pin_14);		// BIN1 = 1
		GPIO_ResetBits(GPIOE, GPIO_Pin_13);		// BIN2 = 0
		PWM_SetCompare5(-motor_attack_speed);		// 设置PWM占空比
	} 
    else 
    {
		// 电机B停止
		GPIO_ResetBits(GPIOE, GPIO_Pin_14);		// BIN1 = 0
		GPIO_ResetBits(GPIOE, GPIO_Pin_13);		// BIN2 = 0
		PWM_SetCompare5(0);					// PWM = 0
	}

}
