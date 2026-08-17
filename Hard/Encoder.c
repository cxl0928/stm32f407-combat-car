#include <stm32f4xx.h>


// TIM2: PA5-CH1, PB3-CH2
    // TIM3: PA6-CH1, PA7-CH2  
    // TIM4: PD12-CH1, PD13-CH2
    // TIM5: PA0-CH1, PA1-CH2

/**
  * @brief 编码器GPIO初始化函数
  * @param  无
  * @retval 无
  * @note   初始化PA6和PA7作为TIM3的编码器输入引脚
  *         配置为复用功能、开漏输出、上拉模式
  */
void GPIO_Init_Encoder(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    // 使能GPIOA时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);
    
    // 配置编码器引脚 PA6和PA7 (TIM3_CH1和TIM3_CH2)
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6 | GPIO_Pin_7|GPIO_Pin_0|GPIO_Pin_1|GPIO_Pin_5;      // 选择PA6和PA7引脚
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;                // 设置为复用功能模式
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;          // 引脚速度100MHz
    GPIO_InitStructure.GPIO_OType = GPIO_OType_OD;              // 开漏输出模式
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;                // 上拉电阻使能
    GPIO_Init(GPIOA, &GPIO_InitStructure);                      // 初始化GPIOA
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;
		GPIO_Init(GPIOB, &GPIO_InitStructure);
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13|GPIO_Pin_12;
		GPIO_Init(GPIOD, &GPIO_InitStructure);
    // 配置引脚复用功能
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource6, GPIO_AF_TIM3);     // PA6复用为TIM3通道1
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource7, GPIO_AF_TIM3);     // PA7复用为TIM3通道2
	
		GPIO_PinAFConfig(GPIOA, GPIO_PinSource0, GPIO_AF_TIM5); 
		GPIO_PinAFConfig(GPIOA, GPIO_PinSource1, GPIO_AF_TIM5); 
	
		GPIO_PinAFConfig(GPIOA, GPIO_PinSource5, GPIO_AF_TIM2); 
		GPIO_PinAFConfig(GPIOB, GPIO_PinSource3, GPIO_AF_TIM2); 
		
		GPIO_PinAFConfig(GPIOD, GPIO_PinSource12, GPIO_AF_TIM4); 
		GPIO_PinAFConfig(GPIOD, GPIO_PinSource13, GPIO_AF_TIM4); 
}

/**
  * @brief TIM3编码器模式初始化函数
  * @param  无
  * @retval 无
  * @note   配置TIM3为编码器接口模式，支持4倍频计数
  *         使用TI1和TI2模式，上升沿触发
  */
void TIM3_Encoder_Init(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_ICInitTypeDef TIM_ICInitStructure;
    
    // 初始化GPIO引脚
    GPIO_Init_Encoder();
    
    // 使能TIM3时钟
		RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
		RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);
		RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM5, ENABLE);
    
    // 定时器时基单元配置
    TIM_TimeBaseStructure.TIM_Prescaler = 0;                    // 预分频器，0表示不分频
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up; // 计数器向上计数模式
    TIM_TimeBaseStructure.TIM_Period = 0xFFFF;                  // 自动重装载值，16位最大值
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;     // 时钟分频，不分频
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);             // 初始化TIM3时基单元
		TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure);
		TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure);
		TIM_TimeBaseInit(TIM5, &TIM_TimeBaseStructure);
    
    // 编码器接口配置 - TI1和TI2模式，4倍频计数
    TIM_EncoderInterfaceConfig(TIM2, TIM_EncoderMode_TI12, 
                              TIM_ICPolarity_Rising, TIM_ICPolarity_Rising);
		TIM_EncoderInterfaceConfig(TIM3, TIM_EncoderMode_TI12, 
                              TIM_ICPolarity_Rising, TIM_ICPolarity_Rising);
		TIM_EncoderInterfaceConfig(TIM4, TIM_EncoderMode_TI12, 
                              TIM_ICPolarity_Rising, TIM_ICPolarity_Rising);
		TIM_EncoderInterfaceConfig(TIM5, TIM_EncoderMode_TI12, 
                              TIM_ICPolarity_Rising, TIM_ICPolarity_Rising);
    
    // 输入捕获通道1配置 (PA6 - TIM3_CH1)
    TIM_ICInitStructure.TIM_Channel = TIM_Channel_1;            // 选择通道1
    TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising; // 上升沿捕获
    TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_DirectTI; // 直接输入模式
    TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;       // 不分频
    TIM_ICInitStructure.TIM_ICFilter = 0x6;                     // 滤波器值，减少信号抖动
    TIM_ICInit(TIM2, &TIM_ICInitStructure);                     // 初始化通道1
    TIM_ICInit(TIM3, &TIM_ICInitStructure); 
		TIM_ICInit(TIM4, &TIM_ICInitStructure); 
		TIM_ICInit(TIM5, &TIM_ICInitStructure); 
    // 输入捕获通道2配置 (PA7 - TIM3_CH2)
    TIM_ICInitStructure.TIM_Channel = TIM_Channel_2;            // 选择通道2
    TIM_ICInitStructure.TIM_ICPolarity = TIM_ICPolarity_Rising; // 上升沿捕获
    TIM_ICInitStructure.TIM_ICSelection = TIM_ICSelection_IndirectTI; // 间接输入模式
    TIM_ICInitStructure.TIM_ICPrescaler = TIM_ICPSC_DIV1;       // 不分频
    TIM_ICInitStructure.TIM_ICFilter = 0x6;                     // 滤波器值，减少信号抖动
    TIM_ICInit(TIM2, &TIM_ICInitStructure);                     // 初始化通道2
		TIM_ICInit(TIM3, &TIM_ICInitStructure);
		TIM_ICInit(TIM4, &TIM_ICInitStructure);
		TIM_ICInit(TIM5, &TIM_ICInitStructure);
    
    // 清除计数器初始值
    TIM_SetCounter(TIM2, 0);
		TIM_SetCounter(TIM3, 0);
		TIM_SetCounter(TIM4, 0);
    TIM_SetCounter(TIM5, 0);
    // 使能TIM3定时器
    TIM_Cmd(TIM2, ENABLE);
		TIM_Cmd(TIM3, ENABLE);
		TIM_Cmd(TIM4, ENABLE);
		TIM_Cmd(TIM5, ENABLE);
		
}

/**
  * @brief 获取编码器增量值函数
  * @param  无
  * @retval int16_t 自上此调用后编码器的增量计数值
  * @note   读取当前计数值并清零计数器
  *         返回值为有符号16位整数，支持正反转计数
  *         注意：此函数会清零计数器，不要在中断中调用
  */
int16_t Encoder_Get_1(void)
{
    int16_t Temp;                           // 临时变量存储计数值
    Temp = TIM_GetCounter(TIM2);            // 读取TIM3当前计数值
    TIM_SetCounter(TIM2, 0);                // 清零TIM3计数器
    return Temp;                            // 返回增量计数值
}

int16_t Encoder_Get_2(void)
{
    int16_t Temp;                           // 临时变量存储计数值
    Temp = TIM_GetCounter(TIM3);            // 读取TIM3当前计数值
    TIM_SetCounter(TIM3, 0);                // 清零TIM3计数器
    return Temp;                            // 返回增量计数值
}
int16_t Encoder_Get_3(void)
{
    int16_t Temp;                           // 临时变量存储计数值
    Temp = TIM_GetCounter(TIM4);            // 读取TIM3当前计数值
    TIM_SetCounter(TIM4, 0);                // 清零TIM3计数器
    return Temp;                            // 返回增量计数值
}
int16_t Encoder_Get_4(void)
{
    int16_t Temp;                           // 临时变量存储计数值
    Temp = TIM_GetCounter(TIM5);            // 读取TIM3当前计数值
    TIM_SetCounter(TIM5, 0);                // 清零TIM3计数器
    return Temp;                            // 返回增量计数值
}
/**
  * @brief 定时器TIM4初始化函数
  * @param  无
  * @retval 无
  * @note   初始化TIM4为定时中断模式
  *         配置为10ms中断周期（84MHz主频，预分频168-1，周期100-1）
  *         用于定期采样编码器速度等任务
  */
void Timer_Init(void)
{
    /*开启时钟*/
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6, ENABLE);        // 开启TIM6时钟（修正）
    
    /*配置时钟源*/
    TIM_InternalClockConfig(TIM6);                              // 选择内部时钟源
    
    /*时基单元初始化*/
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;     // 时钟分频，不分频
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up; // 向上计数模式
    TIM_TimeBaseInitStructure.TIM_Period = 10000 - 1;                 // 自动重装载值，100-1
    TIM_TimeBaseInitStructure.TIM_Prescaler = 168 - 1;              // 预分频器，168-1
    TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;            // 重复计数器（基本定时器无用）
    TIM_TimeBaseInit(TIM6, &TIM_TimeBaseInitStructure);             // 初始化TIM6时基单元（修正）
    
    /*中断输出配置*/
    TIM_ClearFlag(TIM6, TIM_FLAG_Update);                       // 清除更新标志位
                                                                // 防止初始化后立即进入中断
    TIM_ITConfig(TIM6, TIM_IT_Update, ENABLE);                  // 使能更新中断
    
    /*NVIC中断分组*/
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);             // 设置NVIC优先级分组2
                                                                // 抢占优先级：0-3，响应优先级：0-3
    
    /*NVIC配置*/
    NVIC_InitTypeDef NVIC_InitStructure;
    NVIC_InitStructure.NVIC_IRQChannel = TIM6_DAC_IRQn;         // TIM6中断通道（修正）
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;             // 使能中断通道
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;   // 抢占优先级2
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;          // 响应优先级1
    NVIC_Init(&NVIC_InitStructure);                             // 初始化NVIC
    
    /*TIM使能*/
    TIM_Cmd(TIM6, ENABLE);                                      // 使能TIM6定时器（修正）
}

/**
  * @brief TIM4中断服务函数模板
  * @param  无
  * @retval 无
  * @note   定时器4中断处理函数，每10ms执行一次
  *         需要用户在此函数中添加具体的中断处理逻辑
  *         必须清除中断挂起位
  */
/* 
void TIM4_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM4, TIM_IT_Update) == SET)            // 检查更新中断标志
    {
        // 在此处添加中断处理代码
        // 例如：速度计算、数据采样等
        
        TIM_ClearITPendingBit(TIM4, TIM_IT_Update);             // 清除中断挂起位
    }
}
*/
