#include "main.h"

void Pid_Init(PID_Controller *pid, float Kp, float Ki, float Kd, 
                         float output_max, float output_min)
{
    pid->Kp = Kp;
    pid->Ki = Ki;
    pid->Kd = Kd;
    pid->prev_error = 0.0f;
    pid->prev_error2 = 0.0f;
    pid->output_max = output_max;
    pid->output_min = output_min;
    pid->output = 0.0f;
}

float Pid_main(PID_Controller *pid, float setpoint, float measured)
{
	   // 计算当前误差 = 目标速度 - 实际速度
    float error = setpoint - measured;
    
    // 计算增量式PID输出
    float delta_output = pid->Kp * (error - pid->prev_error) +    // 比例项：误差变化量
                        pid->Ki * error +                         // 积分项：当前误差
                        pid->Kd * (error - 2 * pid->prev_error + pid->prev_error2); // 微分项：误差变化率
    
    // 更新输出值（累积增量）
    pid->output += delta_output;
    
    // 输出限幅，确保在合理范围内
    if (pid->output > pid->output_max) {
        pid->output = pid->output_max;
    } else if (pid->output < pid->output_min) {
        pid->output = pid->output_min;
    }
    
    // 更新误差历史记录
    pid->prev_error2 = pid->prev_error;  // 保存上上次误差
    pid->prev_error = error;             // 保存上次误差
    
    return pid->output;  // 返回PID计算得到的输出值
}
