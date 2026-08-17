#include "sys.h"
#include <stm32f4xx.h>

//////////////////////////////////////////////////////////////////////////////////	 
//ϵͳ֐¶Ϸ֗鉨փ»¯		   
//********************************************************************************  
//THUMBָÁ֧³ֻ㱠ĚÁª
//²ɓÈ珂·½·¨ʵϖִА»㱠ָÁI  
void WFI_SET(void)
{
	__ASM volatile("wfi");		  
}
//¹رՋùӐ֐¶ύ
void INTX_DISABLE(void)
{		  
	__ASM volatile("cpsid i");
}
//¿ªƴ˹Ӑ֐¶ύ
void INTX_ENABLE(void)
{
	__ASM volatile("cpsie i");		  
}
//ɨփջ¶¥µؖ·
//addr:ջ¶¥µؖ·
void MSR_MSP(u32 addr) 
{
    __set_MSP(addr);
}


//stm32 ͨӃ͢ɨ³õʼ»¯·½°¸£¬·½±㲻ͬоƬֲ҆
void My_GPIO_Init(GPIO_TypeDef* GPIOx, uint16_t GPIO_Pin,GPIO_My_TypeDef mode,GPIO_My_TypeDef up_down,GPIO_My_TypeDef speed)
{
	GPIO_InitTypeDef  GPIO_InitStructure;
   
    // STM32F4系列的时钟使能 - 保持原有逻辑但修正总线
    if (GPIOx == GPIOA) RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);
    else if (GPIOx == GPIOB) RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
    else if (GPIOx == GPIOC) RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
    else if (GPIOx == GPIOD) RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);
    else if (GPIOx == GPIOE) RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
    else if (GPIOx == GPIOF) RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF, ENABLE);
    else if (GPIOx == GPIOG) RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOG, ENABLE);
 
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin;        
 
    // 保持原有的模式判断逻辑，但使用STM32F4的正确模式定义
	if(mode==GPIO_AD_IN) 
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AN;
	if(mode==GPIO_FK_IN && up_down==GPIO_P_NO) 
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	if(mode==GPIO_FK_IN && up_down==GPIO_P_DOWN)
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	if(mode==GPIO_FK_IN && up_down==GPIO_P_UP)
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	if(mode==GPIO_KL_OUT)
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	if(mode==GPIO_TW_OUT)
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	if(mode==GPIO_KL_AF_OUT)
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	if(mode==GPIO_TW_AF_OUT)		
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;

    // 添加上拉/下拉配置 - 保持原有逻辑
    if(up_down==GPIO_P_DOWN)
        GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;
    else if(up_down==GPIO_P_UP)
        GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    else
        GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;

    // 设置输出类型 - 保持原有逻辑
    if(mode==GPIO_KL_OUT || mode==GPIO_KL_AF_OUT)
        GPIO_InitStructure.GPIO_OType = GPIO_OType_OD;
    else
        GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;

 	// STM32F4系列的速度配置 - 保持原有逻辑但修正数值
	if(speed==GPIO_2MHz)
		GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz; 
	if(speed==GPIO_25MHz)
		GPIO_InitStructure.GPIO_Speed = GPIO_Speed_25MHz;
	if(speed==GPIO_50MHz)
		GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;               

    GPIO_Init(GPIOx, &GPIO_InitStructure);         	
}

u32 power(u32 x,u32 y)
{
		u32 mul = 1;

		u32 i;
		for( i = 0;i<y;i++)
		{
				mul = mul * x;
		}
		return mul;
}

u32 log_2(u32 x)
{
		u8 i=0;
		while(1)
		{
				if(power(2,i)==x)
					return i;
				else
					i++;
		}
}