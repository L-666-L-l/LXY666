/**
  ******************************************************************************
  * @file    bsp_usart.c
  * @brief   串口驱动（USART1，PA9=TX / PA10=RX，115200 8-N-1）
  *
  *          收：RXNE 中断把字节塞进 64 字节环形缓冲，主循环慢慢取，
  *              缓冲满了就丢掉最新字节（不会卡死中断）。
  *          发：查 TXE 标志阻塞发送。115200 下一个字节约 87us，
  *              打一整行 20 字符约 1.7ms，对按键响应没影响。
  ******************************************************************************
  */
#include "bsp_usart.h"

/* ------------------------------ 硬件相关宏 ------------------------------ */
#define USART_X             USART1
#define USART_X_IRQn        USART1_IRQn
#define USART_X_CLK         RCC_APB2Periph_USART1

#define USART_TX_PORT       GPIOA
#define USART_TX_PIN        GPIO_Pin_9
#define USART_RX_PORT       GPIOA
#define USART_RX_PIN        GPIO_Pin_10
#define USART_GPIO_CLK      RCC_APB2Periph_GPIOA

/* 抢占优先级：按键 0/1 > 串口 2 > SysTick 3（最低） */
#define USART_PRE_PRIO      2

/* ------------------------------ 接收环形缓冲 ---------------------------- */
#define RX_BUF_SIZE         64
#define RX_BUF_MASK         (RX_BUF_SIZE - 1u)     /* 必须是 2 的幂 */

static volatile uint8_t s_rx_buf[RX_BUF_SIZE];
static volatile uint8_t s_rx_head = 0;          /* 中断里写 */
static volatile uint8_t s_rx_tail = 0;          /* 主循环里读 */

/**
  * @brief  串口初始化：GPIO + USART1 + RXNE 中断
  */
void Uart_Init(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef  NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(USART_GPIO_CLK | USART_X_CLK, ENABLE);

    /* TX：复用推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = USART_TX_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(USART_TX_PORT, &GPIO_InitStructure);

    /* RX：浮空输入（CH340 空闲时把线上拉高） */
    GPIO_InitStructure.GPIO_Pin  = USART_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(USART_RX_PORT, &GPIO_InitStructure);

    /* 115200-8-N-1，收发都开 */
    USART_InitStructure.USART_BaudRate            = USART_BAUD_RATE;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART_X, &USART_InitStructure);

    USART_ITConfig(USART_X, USART_IT_RXNE, ENABLE);      /* 收到一个字节就中断 */

    NVIC_InitStructure.NVIC_IRQChannel                   = USART_X_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = USART_PRE_PRIO;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_Cmd(USART_X, ENABLE);
}

/**
  * @brief  发送一个字节（等 TXE 置位，不会丢字节）
  */
void Uart_SendByte(uint8_t ch)
{
    USART_SendData(USART_X, (uint16_t)ch);
    while (USART_GetFlagStatus(USART_X, USART_FLAG_TXE) == RESET)
    {
        /* 等移位寄存器空出来 */
    }
}

/**
  * @brief  发送字符串
  */
void Uart_SendString(const char *str)
{
    while (*str != '\0')
    {
        Uart_SendByte((uint8_t)(*str));
        str++;
    }
}

/**
  * @brief  发送十进制无符号整数（不用 sprintf，省空间）
  */
void Uart_SendUint(uint32_t value)
{
    char     buf[11];
    uint8_t  i = 0;

    if (value == 0)
    {
        Uart_SendByte('0');
        return;
    }

    while (value > 0)
    {
        buf[i++] = (char)('0' + (value % 10u));
        value /= 10u;
    }

    while (i > 0)
    {
        Uart_SendByte((uint8_t)buf[--i]);
    }
}

/**
  * @brief  从环形缓冲取一个字节（非阻塞）
  * @retval 1 = 取到一字节，0 = 缓冲里没有数据
  */
uint8_t Uart_ReadByte(uint8_t *ch)
{
    if (s_rx_head == s_rx_tail)
    {
        return 0;
    }

    *ch = s_rx_buf[s_rx_tail];
    s_rx_tail = (uint8_t)((s_rx_tail + 1u) & RX_BUF_MASK);
    return 1;
}

/**
  * @brief  USART1 中断：收到字节就存进缓冲
  */
void USART1_IRQHandler(void)
{
    uint8_t ch;
    uint8_t next;

    if (USART_GetITStatus(USART_X, USART_IT_RXNE) == RESET &&
        USART_GetFlagStatus(USART_X, USART_FLAG_ORE) == RESET)
    {
        return;                                 /* 不是接收中断，退出 */
    }

    ch = (uint8_t)USART_ReceiveData(USART_X);   /* 读 DR：清 RXNE，同时清溢出标志 */

    next = (uint8_t)((s_rx_head + 1u) & RX_BUF_MASK);
    if (next != s_rx_tail)                      /* 缓冲没满才存，满了丢新字节 */
    {
        s_rx_buf[s_rx_head] = ch;
        s_rx_head = next;
    }
}