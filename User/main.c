#include "stm32f4xx.h"                  // Device header
#include "main.h"

float gx,gy,gz;
float Target_angle;
int16_t left_pwm = 0, right_pwm = 0;
int16_t last_left_speed = 0,last_right_speed=0;
int16_t last_left_speed1 = 0,last_right_speed1=0;
uint16_t throttle;
int pid_flag=0;
int a=0;
int pid_bzw=0;
// 定义油门新范围参数
#define THROTTLE_MIN 192    // 新正向最大值
#define THROTTLE_MID 992    // 中点（不变）
#define THROTTLE_MAX 1792   // 新反向最大值
#define PWM_MAX 999        // PWM输出最大值
#define PWM_LIMIT 550       // 限制模式下的PWM最大值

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
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
	GPIO_Init(GPIOD, &GPIO_InitStructure);
	
	// 默认所有LED都为低电平
	GPIO_ResetBits(GPIOD, GPIO_Pin_2 );
}

// LED控制函数
void LED_Control(void)
{

	 if(sbus_channels[7]!=1792)
	{
	GPIO_SetBits(GPIOD, GPIO_Pin_2); 
	}
	else 
	{
	GPIO_ResetBits(GPIOD, GPIO_Pin_2); 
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

void BF_Warning(void)
{
	 if(sbus_connected==0)
	{
		while(1)
		{	
		GPIO_ResetBits(GPIOE, GPIO_Pin_15);
		delay_ms(50);
		GPIO_SetBits(GPIOE, GPIO_Pin_15);
		delay_ms(50);
			if(sbus_connected==1)break;
		}
	}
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
    

    while(1){
        // 失控保护：如果手柄断开连接
        if(sbus_connected == 0)
        {
            GPIO_ResetBits(GPIOE, GPIO_Pin_15);
            Attack(0);
            Motor(0,0);
            GPIO_SetBits(GPIOD, GPIO_Pin_2);
            delay_ms(50);
            GPIO_ResetBits(GPIOD, GPIO_Pin_2);
            delay_ms(50); // 添加延时避免过于频繁的检测
            continue; // 跳过后续处理，继续检测连接状态
        }
        
        // 正常控制逻辑
        MPU6050_DMP_Get_Data(&gx, &gy, &gz);
        if(gy>=150|gy<=-150)GPIO_ResetBits(GPIOE, GPIO_Pin_15);
        else GPIO_SetBits(GPIOE, GPIO_Pin_15);
        UART1_Printf("%f,%f\r\n", Target_angle, gz);
        
        // 调用LED控制函数
        LED_Control();
        
        if(sbus_channels[5]==1792)
        {
            GPIO_SetBits(GPIOD, GPIO_Pin_2);
            delay_ms(50);
            GPIO_ResetBits(GPIOD, GPIO_Pin_2);
        }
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

        if(sbus_channels[5] == 192&&sbus_channels[4] == 992)
        {
            if(sbus_channels[7]==192)Attack(999);
            if(sbus_channels[7]==1792)Attack(0);
            if(sbus_channels[7]==992){Attack(550);}
            
    // 获取摇杆数据
    throttle = sbus_channels[2];  // 油门通道，192为正向，1792为反向
    uint16_t steering = sbus_channels[0];  // 控制转向
    
    // 重新计算基础速度 - 修正映射关系（新范围192-1792）
    int16_t base_speed = 0;
    int32_t temp_calc;  // 用于中间计算，避免溢出
    
    // 将油门值192-1792映射到-1000到+1000
    // 992时对应0，993-1792映射到200到+1000，991-192映射到-200到-1000
    if(throttle < THROTTLE_MID)  // 反向区域（192-991）
    {
        // 限制最小值，防止超出范围
        if(throttle < THROTTLE_MIN) throttle = THROTTLE_MIN;
        // 计算：192→-1000，991→-200
        temp_calc = (int32_t)(throttle - THROTTLE_MIN) * 800;  // 范围：-1000到-200
        base_speed = -1000 + temp_calc / (THROTTLE_MID - 1 - THROTTLE_MIN);
    }
    else if(throttle > THROTTLE_MID)  // 正向区域（993-1792）
    {
        // 限制最大值，防止超出范围
        if(throttle > THROTTLE_MAX) throttle = THROTTLE_MAX;
        // 计算：993→200，1792→+1000
        temp_calc = (int32_t)(throttle - THROTTLE_MID - 1) * 800;  // 范围：200到+1000
        base_speed = 200 + temp_calc / (THROTTLE_MAX - THROTTLE_MID - 1);
    }
    // 中点992时base_speed保持0
    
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
