#ifndef __MPU6050_H
#define __MPU6050_H
#include <stm32f4xx.h>

u8 MPU6050_DMP_Get_Data(float *pitch, float *roll, float *yaw);
void Overall_Init(void);

#endif




