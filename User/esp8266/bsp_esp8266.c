/**
  ******************************************************************************
  * @file    bsp_esp8266.c
  * @brief   野火指南者板载 ESP8266 模组底层驱动源文件
  * @note    PB10=USART3_TX 复用推挽输出，PB11=USART3_RX 浮空输入；
  *          PB8=CH_PD 使能（高有效），PB9=RST 复位（低有效）。
  *          接收中断服务函数内聚在本文件，只写环形缓冲。
  ******************************************************************************
  */

#include "bsp_esp8266.h"
#include "bsp_delay.h"

/* 接收环形缓冲 */
static volatile char     s_rxBuf[ESP8266_RX_BUF_SIZE];
static volatile uint16_t s_rxHead = 0;   /* 写位置（中断里推进） */
static volatile uint16_t s_rxTail = 0;   /* 读位置（任务里推进） */

/**
 * @brief  初始化 EN(PB8)/RST(PB9) 为推挽输出，默认使能模块、不复位
 */
void ESP8266_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    /* CH_PD = PB8，推挽输出，默认高电平使能 */
    GPIO_InitStructure.GPIO_Pin   = ESP8266_EN_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ESP8266_EN_PORT, &GPIO_InitStructure);
    GPIO_SetBits(ESP8266_EN_PORT, ESP8266_EN_PIN);

    /* RST = PB9，推挽输出，默认高电平（正常工作态） */
    GPIO_InitStructure.GPIO_Pin   = ESP8266_RST_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ESP8266_RST_PORT, &GPIO_InitStructure);
    GPIO_SetBits(ESP8266_RST_PORT, ESP8266_RST_PIN);
}

/**
 * @brief  初始化 USART3：PB10/PB11 + 115200-8-N-1 + 接收中断
 */
void ESP8266_USART_Config(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef  NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(ESP8266_USART_CLK, ENABLE);

    /* TX = PB10，复用推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = ESP8266_TX_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ESP8266_TX_PORT, &GPIO_InitStructure);

    /* RX = PB11，浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = ESP8266_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(ESP8266_RX_PORT, &GPIO_InitStructure);

    /* USART3 参数：115200 / 8 位 / 1 停止位 / 无校验 */
    USART_InitStructure.USART_BaudRate            = ESP8266_BAUDRATE;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(ESP8266_USART, &USART_InitStructure);

    /* 接收非空中断 */
    USART_ITConfig(ESP8266_USART, USART_IT_RXNE, ENABLE);

    /* NVIC：抢占优先级 6（不低于 configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY=5） */
    NVIC_InitStructure.NVIC_IRQChannel                   = ESP8266_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x06;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_Cmd(ESP8266_USART, ENABLE);
}

/**
 * @brief  使能/关闭 ESP8266（控制 CH_PD）
 */
void ESP8266_Enable(uint8_t on)
{
    if (on)
    {
        GPIO_SetBits(ESP8266_EN_PORT, ESP8266_EN_PIN);
    }
    else
    {
        GPIO_ResetBits(ESP8266_EN_PORT, ESP8266_EN_PIN);
    }
}

/**
 * @brief  硬件复位 ESP8266：RST 拉低 20ms 再拉高
 */
void ESP8266_HardReset(void)
{
    GPIO_SetBits(ESP8266_EN_PORT, ESP8266_EN_PIN);
    GPIO_ResetBits(ESP8266_RST_PORT, ESP8266_RST_PIN);
    Delay_ms(20);
    GPIO_SetBits(ESP8266_RST_PORT, ESP8266_RST_PIN);
    Delay_ms(50);
}

/**
 * @brief  发送一个字节（等待发送寄存器空）
 */
void ESP8266_SendByte(char byte)
{
    while (USART_GetFlagStatus(ESP8266_USART, USART_FLAG_TXE) == RESET);
    USART_SendData(ESP8266_USART, (uint16_t)byte);
}

/**
 * @brief  发送字符串（遇 '\0' 结束）
 */
void ESP8266_SendString(const char *str)
{
    while (*str != '\0')
    {
        ESP8266_SendByte(*str);
        str++;
    }
}

/**
 * @brief  发送定长数据
 */
void ESP8266_SendData(const char *buf, uint16_t len)
{
    uint16_t i;

    for (i = 0; i < len; i++)
    {
        ESP8266_SendByte(buf[i]);
    }
}

/**
 * @brief  USART3 接收中断服务函数
 */
void USART3_IRQHandler(void)
{
    uint16_t next;

    if (USART_GetITStatus(ESP8266_USART, USART_IT_RXNE) != RESET)
    {
        next = (s_rxHead + 1) % ESP8266_RX_BUF_SIZE;
        if (next != s_rxTail)
        {
            s_rxBuf[s_rxHead] = (char)USART_ReceiveData(ESP8266_USART);
            s_rxHead = next;
        }
        else
        {
            (void)USART_ReceiveData(ESP8266_USART);
        }
    }
}

/**
 * @brief  从环形缓冲取一个字节
 * @retval 1=取到数据，0=缓冲为空
 */
char ESP8266_GetRxByte(char *pByte)
{
    if (s_rxTail != s_rxHead)
    {
        *pByte = s_rxBuf[s_rxTail];
        s_rxTail = (s_rxTail + 1) % ESP8266_RX_BUF_SIZE;
        return 1;
    }
    return 0;
}

/**
 * @brief  清空接收环形缓冲（丢弃未读字节）
 */
void ESP8266_RxClear(void)
{
    s_rxTail = s_rxHead;
}
