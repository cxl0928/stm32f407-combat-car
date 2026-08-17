#include "stm32f4xx.h"                  // Device header
#include "main.h"

float gx,gy,gz;
float Target_angle;
int16_t left_pwm = 0, right_pwm = 0;
int16_t last_left_speed = 0,last_right_speed=0;
int16_t last_left_speed1 = 0,last_right_speed1=0;
uint16_t throttle;
int pid_flag=0;
int pid_bzw=0;
// 定义油门新范围参数
#define THROTTLE_MIN 192    // 新正向最大值
#define THROTTLE_MID 992    // 中点（不变）
#define THROTTLE_MAX 1792   // 新反向最大值
#define PWM_MAX 999        // PWM输出最大值
#define PWM_LIMIT 550       // 限制模式下的PWM最大值

// 添加变量跟踪遥控器信号状态
uint8_t remote_signal_received = 0;  // 0:未接收到信号, 1:接收到信号
uint32_t last_signal_time = 0;        // 上次接收到信号的时间

PID_Controller PID_sount;

float ab(float a)
{
	float b;
	if(a>=0)
	return a;
	if(a<0)b=-a;
	return b;
}

// PD0、PD1、PD2初始化函数
void LED_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure; 
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);
	
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;   
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;  
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_DOWN;	// 设置为下拉
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz; 
	
	// 初始化PD0、PD1、PD2
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2;
	GPIO_Init(GPIOD, &GPIO_InitStructure);
	
	// 默认所有LED都为低电平
	GPIO_ResetBits(GPIOD, GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2);
}

// LED控制函数
void LED_Control(void)
{
	// 检查是否接收到遥控器信号
	// 如果sbus_channels有非零值，认为接收到信号
	uint8_t signal_detected = 0;
	for(int i = 0; i < SBUS_CHANNELS; i++)
	{
		if(sbus_channels[i] != 0)
		{
			signal_detected = 1;
			break;
		}
	}
	
	// 如果检测到信号，更新最后接收时间
	if(signal_detected)
	{
		last_signal_time = HAL_GetTick(); // 获取当前系统时间
		remote_signal_received = 1;
	}
	else
	{
		// 如果超过100ms没有接收到信号，认为信号丢失
		if(HAL_GetTick() - last_signal_time > 100)
		{
			remote_signal_received = 0;
		}
	}
	
	// 根据条件控制LED
	if(!remote_signal_received)
	{
		// 没接收到遥控器信号：PD0拉高，PD1和PD2拉低
		GPIO_SetBits(GPIOD, GPIO_Pin_0);
		GPIO_ResetBits(GPIOD, GPIO_Pin_1 | GPIO_Pin_2);
	}
	else
	{
		// 接收到遥控器信号：PD1拉高，PD0和PD2拉低
		GPIO_SetBits(GPIOD, GPIO_Pin_1);
		GPIO_ResetBits(GPIOD, GPIO_Pin_0);
		
		// 检查sbus_channels[7]是否等于1792
		if(sbus_channels[7] != 1792)
		{
			// sbus_channels[7]不等于1792：PD2拉高，PD0拉低
			GPIO_SetBits(GPIOD, GPIO_Pin_2);
		}
		else
		{
			// sbus_channels[7]等于1792：PD2拉低
			GPIO_ResetBits(GPIOD, GPIO_Pin_2);
		}
	}
}

void BF_Init(void)
{		
	GPIO_InitTypeDef GPIO_InitStructure; 
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
	
	GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;   
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;  
	GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;	
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz; 
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15;
	GPIO_Init(GPIOE, &GPIO_InitStructure);
	GPIO_SetBits(GPIOE, GPIO_Pin_15);
}
int main(void)
{
 	AinBin_Init();//电机方向初始化
	PWM_Init();//PWM初始化
	Usart3Init(100000);//串口初始化，波特率100000
	Overall_Init();//MPU6050和DMP库初始化 
	BF_Init();
	LED_Init(); // 初始化LED
	
	Serial_Init();
	UART1_Printf("123123123");
	Target_angle=gz;
	/////////////////////////////////////////////
	Pid_Init(&PID_sount,0.5,0,0,1000,0);
	////////////////////////////////////////////

	GPIO_ResetBits(GPIOE, GPIO_Pin_15);
	delay_ms(50);
	GPIO_SetBits(GPIOE, GPIO_Pin_15);
	
	// 初始化信号时间为当前时间
	last_signal_time = HAL_GetTick();

	
	//NVIC_SystemReset();系统复位函数
	while (1)
	{
		
		MPU6050_DMP_Get_Data(&gx, &gy, &gz);
		if(gy>=150|gy<=-150)GPIO_ResetBits(GPIOE, GPIO_Pin_15);
		else GPIO_SetBits(GPIOE, GPIO_Pin_15);
		UART1_Printf("%f,%f\r\n", Target_angle, gz);
		
		// 调用LED控制函数
		LED_Control();
		
			if(sbus_channels[4]==192&&pid_bzw==1)
			{
				pid_bzw=0;
				GPIO_ResetBits(GPIOE, GPIO_Pin_15);
				pid_flag=!pid_flag;
				delay_ms(50);
				GPIO_SetBits(GPIOE, GPIO_Pin_15);
				if(pid_flag==0)
					{
					GPIO_ResetBits(GPIOE, GPIO_Pin_15);
					delay_ms(50);
					GPIO_SetBits(GPIOE, GPIO_Pin_15);
					delay_ms(50);
					GPIO_ResetBits(GPIOE, GPIO_Pin_15);
					delay_ms(50);
					GPIO_SetBits(GPIOE, GPIO_Pin_15);
					delay_ms(50);
					GPIO_ResetBits(GPIOE, GPIO_Pin_15);
					delay_ms(50);
					GPIO_SetBits(GPIOE, GPIO_Pin_15);
					}
			}
			if(sbus_channels[4]==992)
			{
				pid_bzw=1;
			}
			if(sbus_channels[7]==192)Attack(999);
			if(sbus_channels[7]==1792)Attack(0);
			if(sbus_channels[7]==992)Attack(500) ;

if(sbus_channels[5] == 192&&sbus_channels[4] == 992)
{
	  
    // 获取摇杆数据
    throttle = sbus_channels[2];  // 油门通道，192为正向，1792为反向
    uint16_t steering = sbus_channels[0];  // 控制转向
    
    // 重新计算基础速度 - 修正映射关系（新范围192-1792）
    int16_t base_speed = 0;
    int32_t temp_calc;  // 用于中间计算，避免溢出
    
    // 将油门值192-1792映射到-1000到+1000
    // 中点992对应0，192对应+1000，1792对应-1000
    if(throttle < THROTTLE_MID)  // 正向区域（192-992）
    {
        // 限制最小值，防止超出范围
        if(throttle < THROTTLE_MIN) throttle = THROTTLE_MIN;
        // 计算：192→1000，992→0
        temp_calc = (int32_t)(THROTTLE_MID - throttle) * PWM_MAX;
        base_speed = -temp_calc / (THROTTLE_MID - THROTTLE_MIN);
    }
    else if(throttle > THROTTLE_MID)  // 反向区域（992-1792）
    {
        // 限制最大值，防止超出范围
        if(throttle > THROTTLE_MAX) throttle = THROTTLE_MAX;
        // 计算：992→0，1792→-1000
        temp_calc = (int32_t)(throttle - THROTTLE_MID) * PWM_MAX;
        base_speed = temp_calc / (THROTTLE_MAX - THROTTLE_MID);
    }
    // 中点时base_speed保持0
    
    // 限制基础速度范围
    if(sbus_channels[6]==192)
    {
        // 全功率模式，限制在±1000
        if(base_speed > PWM_MAX) base_speed = PWM_MAX;
        if(base_speed < -PWM_MAX) base_speed = -PWM_MAX;
    }
    else
    {
        // 限制模式，限制在±800
        if(base_speed > PWM_LIMIT) base_speed = PWM_LIMIT;
        if(base_speed < -PWM_LIMIT) base_speed = -PWM_LIMIT;
    }
    
    // 计算转向差速 (steering范围: 假设仍为321-1663，中点992)
    int16_t steering_offset = 0;
    if(steering != 992)  // 需要转向
    {
			Target_angle=gz;
        if(steering < 992) {
            // 左转，321~992 映射到 -600~0
            steering_offset = (int16_t)((steering - 992) * 600 / (992 - 321));
        } else {
            // 右转，992~1663 映射到 0~600
            steering_offset = (int16_t)((steering - 992) * 600 / (1663 - 992));
        }
        // 限制差速范围
        if(steering_offset > 450) steering_offset = 450;
        if(steering_offset < -450) steering_offset = -450;
    }

    // 计算左右轮速度 (差速转弯)
    left_pwm = base_speed - steering_offset;   // 左轮速度
    right_pwm = base_speed + steering_offset;  // 右轮速度
		
/////////////////////////////////////////////
		
    if(  (throttle!=992) && (steering==992)&&ab(gz-Target_angle)>1 &&pid_flag==0)//gz左加右减
		{
			
			left_pwm	=	left_pwm+Pid_main(&PID_sount,Target_angle,gz);
			right_pwm	=	right_pwm-Pid_main(&PID_sount,Target_angle,gz);
		}
/////////////////////////////////////////////
		
    // 限制速度范围防止溢出
    if(left_pwm > PWM_MAX) left_pwm = PWM_MAX;
    if(left_pwm < -PWM_MAX) left_pwm = -PWM_MAX;
    if(right_pwm > PWM_MAX) right_pwm = PWM_MAX;
    if(right_pwm < -PWM_MAX) right_pwm = -PWM_MAX;
    

		Motor(right_pwm,left_pwm);
	
}

if(sbus_channels[4]==1792)
{

		Motor(20,20);
}
	}
}