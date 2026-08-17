#include <stm32f4xx.h>
#include "main.h"

// 重复包含stm32f4xx.h可删除，此处保留与原代码一致
#include <stm32f4xx.h>

/**
  * @brief  PWM初始化函数：配置5路PWM输出（TIM9/TIM10/TIM12定时器）
  * @note   芯片型号：STM32F407VGT6
  *         定时器特性：
  *           - TIM9/TIM10：高级定时器，挂载APB2总线（最大时钟168MHz）
  *           - TIM12：通用定时器，挂载APB1总线（最大时钟84MHz）
  *         PWM输出通道映射：
  *           - PE5 -> TIM9_CH1（通道1）
  *           - PE6 -> TIM9_CH2（通道2）
  *           - PB14 -> TIM12_CH1（通道3）
  *           - PB15 -> TIM12_CH2（通道4）
  *           - PB8 -> TIM10_CH1（通道5）
  *         PWM参数：
  *           - 频率：1kHz（由ARR和PSC计算得出）
  *           - 分辨率：1000级（0~999）
  *           - 初始占空比：0%
  * @param  无
  * @retval 无
  */
void PWM_Init(void)
{
    // 1. 时钟使能配置（必须先使能对应外设时钟）
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM9, ENABLE);   // 使能TIM9定时器时钟（APB2总线）
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM10, ENABLE);  // 使能TIM10定时器时钟（APB2总线）
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM12, ENABLE);  // 使能TIM12定时器时钟（APB1总线）
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);  // 使能GPIOE端口时钟（PE5/PE6属于GPIOE）
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);  // 使能GPIOB端口时钟（PB8/PB14/PB15属于GPIOB）
    
    // 2. GPIO引脚配置（PWM输出需配置为复用功能模式）
    GPIO_InitTypeDef GPIO_InitStructure;          // GPIO初始化结构体
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;  // 模式：复用功能（定时器输出）
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;  // 输出速率：50MHz（中等速率）
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;     // 输出类型：推挽输出（适合PWM驱动）
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;       // 上拉电阻（避免引脚悬空）
    
    // 配置PE5（TIM9_CH1）和PE6（TIM9_CH2）引脚
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5 | GPIO_Pin_6;  // 选中PE5和PE6引脚
    GPIO_Init(GPIOE, &GPIO_InitStructure);                  // 应用配置到GPIOE端口
    
    // 配置PB14（TIM12_CH1）、PB15（TIM12_CH2）、PB8（TIM10_CH1）引脚
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14 | GPIO_Pin_15 | GPIO_Pin_8;  // 选中PB14/PB15/PB8引脚
    GPIO_Init(GPIOB, &GPIO_InitStructure);                                // 应用配置到GPIOB端口
    
    // 3. GPIO复用功能映射（将引脚与对应定时器通道绑定）
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource5, GPIO_AF_TIM9);   // PE5 -> 复用为TIM9_CH1
    GPIO_PinAFConfig(GPIOE, GPIO_PinSource6, GPIO_AF_TIM9);   // PE6 -> 复用为TIM9_CH2
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource14, GPIO_AF_TIM12);  // PB14 -> 复用为TIM12_CH1（注意：TIM12复用编号为AF9）
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource15, GPIO_AF_TIM12);  // PB15 -> 复用为TIM12_CH2
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource8, GPIO_AF_TIM10);  // PB8 -> 复用为TIM10_CH1
    
    // 4. 定时器时基配置（设置PWM频率和分辨率）
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;  // 定时器时基结构体
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;  // 时钟分频：不分频（TIMx_CLK = 总线时钟）
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;  // 计数模式：向上计数（0→ARR循环）
    TIM_TimeBaseInitStructure.TIM_Period = 1000 - 1;        // 自动重载值（ARR）：999（计数范围0~999，共1000级）
    TIM_TimeBaseInitStructure.TIM_Prescaler = 168 - 1;      // 预分频器（PSC）：167（APB2时钟168MHz→168MHz/(167+1)=1MHz）
    TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;    // 重复计数器：0（仅高级定时器有效，此处无用）
    
    // 应用时基配置到3个定时器（TIM9/TIM12/TIM10）
    TIM_TimeBaseInit(TIM9, &TIM_TimeBaseInitStructure);
    TIM_TimeBaseInit(TIM12, &TIM_TimeBaseInitStructure);
    TIM_TimeBaseInit(TIM10, &TIM_TimeBaseInitStructure);
    
    // 5. PWM输出比较配置（设置PWM模式和输出特性）
    TIM_OCInitTypeDef TIM_OCInitStructure;  // 输出比较结构体
    TIM_OCStructInit(&TIM_OCInitStructure); // 初始化结构体默认值（避免未赋值字段出错）
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;  // PWM模式1：CNT < CCR时输出有效电平
    TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_High;  // 输出极性：高电平有效（PWM高电平为有效状态）
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;  // 使能输出通道
    TIM_OCInitStructure.TIM_Pulse = 0;                     // 初始比较值（CCR）：0（占空比0%）
    
    // 配置TIM9的2个通道（CH1/CH2）
    TIM_OC1Init(TIM9, &TIM_OCInitStructure);  // TIM9_CH1（PE5）- PWM1模式
    TIM_OC2Init(TIM9, &TIM_OCInitStructure);  // TIM9_CH2（PE6）- PWM1模式
    
    // 配置TIM12的2个通道（CH1/CH2）
    TIM_OC1Init(TIM12, &TIM_OCInitStructure); // TIM12_CH1（PB14）- PWM1模式
    TIM_OC2Init(TIM12, &TIM_OCInitStructure); // TIM12_CH2（PB15）- PWM1模式
    
    // 配置TIM10的1个通道（CH1）- 单独设置为PWM2模式
    TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM2;  // PWM模式2：CNT > CCR时输出有效电平（与PWM1互补）
    TIM_OC1Init(TIM10, &TIM_OCInitStructure); // TIM10_CH1（PB8）- PWM2模式
    
    // 6. 使能预装载寄存器（确保PWM参数更新同步，避免毛刺）
    TIM_OC1PreloadConfig(TIM9, TIM_OCPreload_Enable);  // 使能TIM9_CH1预装载
    TIM_OC2PreloadConfig(TIM9, TIM_OCPreload_Enable);  // 使能TIM9_CH2预装载
    TIM_OC1PreloadConfig(TIM12, TIM_OCPreload_Enable); // 使能TIM12_CH1预装载
    TIM_OC2PreloadConfig(TIM12, TIM_OCPreload_Enable); // 使能TIM12_CH2预装载
    TIM_OC1PreloadConfig(TIM10, TIM_OCPreload_Enable); // 使能TIM10_CH1预装载
    
    TIM_ARRPreloadConfig(TIM9, ENABLE);  // 使能TIM9自动重载预装载（ARR值更新同步）
    TIM_ARRPreloadConfig(TIM12, ENABLE); // 使能TIM12自动重载预装载
    TIM_ARRPreloadConfig(TIM10, ENABLE); // 使能TIM10自动重载预装载
    
    // 7. 使能定时器（开始PWM输出）
    TIM_Cmd(TIM9, ENABLE);  // 启动TIM9定时器
    TIM_Cmd(TIM12, ENABLE); // 启动TIM12定时器
    TIM_Cmd(TIM10, ENABLE); // 启动TIM10定时器
}

/**
  * @brief  设置PWM通道1（TIM9_CH1 - PE5）占空比
  * @param  Compare：比较值（CCR），范围0~999（对应占空比0%~100%）
  * @retval 无
  */
void PWM_SetCompare1(uint16_t Compare) 
{
    TIM_SetCompare1(TIM9, Compare);  // 更新TIM9_CH1的比较值
}

/**
  * @brief  设置PWM通道2（TIM9_CH2 - PE6）占空比
  * @param  Compare：比较值（CCR），范围0~999（对应占空比0%~100%）
  * @retval 无
  */
void PWM_SetCompare2(uint16_t Compare) 
{
    TIM_SetCompare2(TIM9, Compare);  // 更新TIM9_CH2的比较值
}

/**
  * @brief  设置PWM通道3（TIM12_CH1 - PB14）占空比
  * @param  Compare：比较值（CCR），范围0~999（对应占空比0%~100%）
  * @retval 无
  */
void PWM_SetCompare3(uint16_t Compare) 
{
    TIM_SetCompare1(TIM12, Compare); // 更新TIM12_CH1的比较值
}

/**
  * @brief  设置PWM通道4（TIM12_CH2 - PB15）占空比
  * @param  Compare：比较值（CCR），范围0~999（对应占空比0%~100%）
  * @retval 无
  */
void PWM_SetCompare4(uint16_t Compare) 
{
    TIM_SetCompare2(TIM12, Compare); // 更新TIM12_CH2的比较值
}

/**
  * @brief  设置PWM通道5（TIM10_CH1 - PB8）占空比
  * @note   此通道为PWM2模式，占空比计算：(ARR - CCR)/ARR * 100%
  * @param  Compare：比较值（CCR），范围0~999（对应占空比100%~0%）
  * @retval 无
  */
void PWM_SetCompare5(uint16_t Compare)
{
    TIM_SetCompare1(TIM10, Compare); // 更新TIM10_CH1的比较值
}
