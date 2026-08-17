#ifndef __PID_H
#define __PID_H
#include <stm32f4xx.h>

// PID结构体定义
typedef struct {
    float Kp;           // 比例系数
    float Ki;           // 积分系数  
    float Kd;           // 微分系数
    float prev_error;   // 上一次误差值
    float prev_error2;  // 上上次误差值（增量式需要）
    float output_max;   // 输出最大值限制
    float output_min;   // 输出最小值限制
    float output;       // 当前输出值
} PID_Controller;

void Pid_Init(PID_Controller *pid, float Kp, float Ki, float Kd, 
                         float output_max, float output_min);
float Pid_main(PID_Controller *pid, float setpoint, float measured);

#endif
