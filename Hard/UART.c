#include <stm32f4xx.h>
#include <stdio.h>
#include <stdarg.h>

// 串口接收相关全局变量
uint8_t Serial_RxData;                     // 存储当前接收到的单个字节数据
char Serial_RxPacket[100];                 // 接收数据包缓冲区，数据包格式"@MSG\r\n"
char *p = Serial_RxPacket;                 // 指向接收缓冲区的指针，用于逐个存储接收到的字符
uint8_t Serial_RxFlag = 0;                 // 数据包接收完成标志位，1表示有完整数据包待处理
uint8_t Temp_RxFlag = 0;                   // 临时接收标志位，1表示正在接收数据包
uint8_t Serial_RxPacket_Length;            // 接收数据包长度（未使用）

/**
  * @brief 串口初始化函数
  * @param  无
  * @retval 无
  * @note   初始化USART1，配置为9600波特率，8位数据位，1位停止位，无校验位
  *         使用PA9作为TX引脚，PA10作为RX引脚
  *         使能接收中断，配置NVIC中断优先级
  */
void Serial_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
    NVIC_InitTypeDef NVIC_InitStruct;
    
    // 1. 使能时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE);       // 使能GPIOA时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);      // 使能USART1时钟
    
    // 2. 配置GPIO
    // PA9 - USART1_TX (发送引脚)
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_9;                      // 选择PA9引脚
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF;                   // 复用功能模式
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;              // 引脚速度50MHz
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;                 // 推挽输出模式
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;                   // 上拉电阻
    GPIO_Init(GPIOA, &GPIO_InitStruct);                         // 初始化PA9
    
    // PA10 - USART1_RX (接收引脚)
    GPIO_InitStruct.GPIO_Pin = GPIO_Pin_10;                     // 选择PA10引脚
    GPIO_Init(GPIOA, &GPIO_InitStruct);                         // 初始化PA10（复用其他参数）
    
    // 3. 配置复用功能
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource9, GPIO_AF_USART1);   // PA9复用为USART1_TX
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource10, GPIO_AF_USART1);  // PA10复用为USART1_RX
    
    // 4. 配置USART串口参数
    USART_InitStruct.USART_BaudRate = 9600;                     // 波特率9600
    USART_InitStruct.USART_WordLength = USART_WordLength_8b;    // 8位数据位
    USART_InitStruct.USART_StopBits = USART_StopBits_1;         // 1位停止位
    USART_InitStruct.USART_Parity = USART_Parity_No;            // 无校验位
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None; // 无硬件流控制
    USART_InitStruct.USART_Mode = USART_Mode_Tx | USART_Mode_Rx; // 使能发送和接收模式
    USART_Init(USART1, &USART_InitStruct);                      // 初始化USART1
    
    // 5. 配置中断
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);              // 使能接收数据寄存器非空中断
    
    // 6. 配置NVIC中断控制器
    NVIC_InitStruct.NVIC_IRQChannel = USART1_IRQn;              // USART1中断通道
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 1;      // 抢占优先级1
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 1;             // 响应优先级1
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;                // 使能中断通道
    NVIC_Init(&NVIC_InitStruct);                                // 初始化NVIC
    
    // 7. 使能USART
    USART_Cmd(USART1, ENABLE);                                  // 使能USART1外设
}

/**
  * @brief 串口发送单个字节
  * @param  Byte: 要发送的字节数据
  * @retval 无
  * @note   通过USART数据寄存器发送数据，等待发送完成
  */
void UART_SendByte(uint8_t Byte)
{
    USART_SendData(USART1, Byte);                               // 写入数据到USART数据寄存器
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET); // 等待发送完成（TXE标志置位）
    // 注意：下次写入数据寄存器会自动清除发送完成标志位
}

/**
  * @brief 串口发送字节数组
  * @param  Array: 要发送的数组首地址
  * @param  Length: 要发送的数组长度
  * @retval 无
  * @note   遍历数组并逐个字节发送
  */
void UART_SendArray(uint8_t *Array, uint16_t Length)
{
    uint16_t i;
    for (i = 0; i < Length; i++)                                // 遍历数组所有元素
    {
        UART_SendByte(Array[i]);                              // 发送当前字节
    }
}

/**
  * @brief 串口发送字符串
  * @param  String: 要发送的字符串首地址
  * @retval 无
  * @note   遍历字符串直到遇到结束符'\0'
  */
void UART_SendString(char *String)
{
    uint8_t i;
    for (i = 0; String[i] != '\0'; i++)                         // 遍历字符串直到结束符
    {
        UART_SendByte(String[i]);                             // 发送当前字符
    }
}

/**
  * @brief printf重定向函数
  * @param  ch: 要发送的字符
  * @param  f: 文件指针（未使用）
  * @retval int: 返回发送的字符
  * @note   将标准库printf函数重定向到串口输出
  */
int UART_fputc(int ch, FILE *f)
{
    UART_SendByte(ch);                                        // 通过串口发送字符
    return ch;                                                  // 返回发送的字符
}

/**
  * @brief 自定义printf格式化输出函数
  * @param  format: 格式化字符串
  * @param  ...: 可变参数列表
  * @retval 无
  * @note   支持类似printf的格式化输出，通过串口发送结果
  */
void UART1_Printf(char *format, ...)
{
    char String[100];                                           // 格式化结果缓冲区
    va_list arg;                                                // 可变参数列表变量
    va_start(arg, format);                                      // 初始化可变参数列表
    vsprintf(String, format, arg);                              // 格式化字符串到缓冲区
    va_end(arg);                                                // 结束可变参数列表
    UART_SendString(String);                                  // 发送格式化后的字符串
}

/**
  * @brief 串口数据包解析函数
  * @param  array: 存储解析结果的整型数组
  * @retval 无
  * @note   从接收缓冲区解析格式为"(数字, 数字)"的数据
  *         例如："(123, 456)"解析为array[0]=123, array[1]=456
  */
void Serial_Analysis(int *array)
{
    sscanf(Serial_RxPacket, "(%d, %d)", array, array + 1);      // 使用sscanf解析格式化字符串
}

/**
  * @brief 获取最近接收的串口数据
  * @param  无
  * @retval uint8_t: 最近接收的字节数据
  * @note   返回Serial_RxData变量的值
  */
uint8_t Serial_GetRxData(void)
{
    return Serial_RxData;                                       // 返回最近接收的字节
}

/**
  * @brief USART1中断服务函数
  * @param  无
  * @retval 无
  * @note   处理串口接收中断，实现数据包接收协议
  *         数据包格式：@开头，r结尾，例如："@数据r"
  *         接收过程中发送'.'作为确认信号
  */
void USART1_IRQHandler(void)
{
    Serial_RxData = USART_ReceiveData(USART1);                  // 读取接收到的数据
    Serial_RxFlag = 1;                                          // 设置接收标志位
    
    // 检测数据包开始标志'@'
    if(Serial_GetRxData() == '@')
    {
        UART_SendByte('.');                                   // 发送开始确认信号
        Temp_RxFlag = 1;                                        // 设置临时接收标志
    }
    
    // 正在接收数据包状态
    if(Temp_RxFlag == 1)
    {
        // 接收数据内容（非开始和结束标志）
        if(Serial_GetRxData() != '@' && Serial_GetRxData() != 'r')
        {
            *p = Serial_RxData;                                 // 存储数据到缓冲区
            p++;                                                // 指针移动到下一个位置
            UART_SendByte('.');                               // 发送数据接收确认
        }
    }
    
    // 检测数据包结束标志'r'
    if(Serial_GetRxData() == 'r')
    {
        *p = '\n';                                             // 添加字符串结束符（应该是'\0'，这里代码有误）
        Temp_RxFlag = 0;                                        // 清除临时接收标志
        p = Serial_RxPacket;                                    // 重置缓冲区指针
    }
    
    USART_ClearITPendingBit(USART1, USART_IT_RXNE);             // 清除接收中断标志位
}
