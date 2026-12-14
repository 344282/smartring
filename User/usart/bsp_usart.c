/**
  ******************************************************************************
  * @file    bsp_usart.c
  * @brief   USART1 串口底层驱动源文件
  * @note    PA9(TX) 复用推挽输出，PA10(RX) 浮空输入；115200-8-N-1。
  *          接收中断服务函数内聚在本文件：中断里只把字节写入环形缓冲，
  *          不在中断里做处理，主循环再取用。不使用任何定时器。
  ******************************************************************************
  */

#include "bsp_usart.h"

/* 接收环形缓冲 */
static volatile uint8_t  s_rxBuf[USART_RX_BUF_SIZE];
static volatile uint16_t s_rxHead = 0;   /* 写位置（中断里推进） */
static volatile uint16_t s_rxTail = 0;   /* 读位置（主循环里推进） */

/**
 * @brief  初始化 USART1：GPIO -> USART 参数 -> NVIC -> 使能
 * @param  无
 * @retval 无
 */
void USART1_Config(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef  NVIC_InitStructure;

    /* ① 使能 GPIOA、USART1 时钟（USART1 挂在 APB2） */
    RCC_APB2PeriphClockCmd(USART1_TX_GPIO_CLK | USART1_RX_GPIO_CLK, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);

    /* ② TX = PA9，复用推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = USART1_TX_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(USART1_TX_GPIO_PORT, &GPIO_InitStructure);

    /* ③ RX = PA10，浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = USART1_RX_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(USART1_RX_GPIO_PORT, &GPIO_InitStructure);

    /* ④ USART1 参数：115200 / 8 位 / 1 停止位 / 无校验 / 收发全双工 */
    USART_InitStructure.USART_BaudRate            = USART1_BAUDRATE;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &USART_InitStructure);

    /* ⑤ 使能“接收非空”中断 */
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

    /* ⑥ NVIC：使能 USART1 中断 */
    NVIC_InitStructure.NVIC_IRQChannel                   = USART1_IRQ_CHANNEL;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x01;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0x00;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    /* ⑦ 使能 USART1 */
    USART_Cmd(USART1, ENABLE);
}

/**
 * @brief  发送一个字节（等待发送寄存器空）
 */
void USART1_SendByte(uint8_t byte)
{
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);
    USART_SendData(USART1, byte);
}

/**
 * @brief  发送字符串（遇 '\0' 结束）
 */
void USART1_SendString(const char *str)
{
    while (*str != '\0')
    {
        USART1_SendByte((uint8_t)*str);
        str++;
    }
}

/**
 * @brief  USART1 接收中断服务函数
 * @note   收到一个字节就写入环形缓冲；缓冲满则丢弃最新字节，防止溢出。
 *         读 USART_ReceiveData() 会自动清 RXNE 标志。
 */
void USART1_IRQHandler(void)
{
    uint16_t next;

    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        next = (s_rxHead + 1) % USART_RX_BUF_SIZE;
        if (next != s_rxTail)              /* 缓冲未满才写 */
        {
            s_rxBuf[s_rxHead] = (uint8_t)USART_ReceiveData(USART1);
            s_rxHead = next;
        }
        else
        {
            (void)USART_ReceiveData(USART1); /* 缓冲满：读掉以清标志，丢弃该字节 */
        }
    }
}

/**
 * @brief  从环形缓冲取一个字节
 * @param  pByte  指向存放结果的变量
 * @retval 1=取到数据，0=缓冲为空
 */
uint8_t USART1_GetRxByte(uint8_t *pByte)
{
    if (s_rxTail != s_rxHead)
    {
        *pByte = s_rxBuf[s_rxTail];
        s_rxTail = (s_rxTail + 1) % USART_RX_BUF_SIZE;
        return 1;
    }
    return 0;
}
