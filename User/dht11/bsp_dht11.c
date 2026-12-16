#include "bsp_dht11.h"

#define DHT11_TIMEOUT_US  (100UL)
#define DHT11_CYCLES_US   (SystemCoreClock / 1000000UL)

#define DWT_CONTROL       (*(volatile uint32_t *)0xE0001000UL)
#define DWT_CYCCNT        (*(volatile uint32_t *)0xE0001004UL)
#define DWT_DEMCR         (*(volatile uint32_t *)0xE000EDFCUL)
#define DWT_CYCCNTENA     (1UL << 0)
#define DWT_TRCENA        (1UL << 24)

static void DHT11_ModeOut(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

static void DHT11_ModeIn(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
}

static uint32_t DHT11_GetCycles(void)
{
    return DWT_CYCCNT;
}

static uint32_t DHT11_ElapsedCycles(uint32_t start)
{
    return DHT11_GetCycles() - start;
}

static void DHT11_Delay_us(uint32_t us)
{
    uint32_t start = DHT11_GetCycles();
    uint32_t ticks = us * DHT11_CYCLES_US;
    while (DHT11_ElapsedCycles(start) < ticks)
    {
    }
}

static void DHT11_Delay_ms(uint32_t ms)
{
    while (ms--)
    {
        DHT11_Delay_us(1000);
    }
}

static uint8_t DHT11_WaitFor(uint8_t level, uint32_t timeoutUs)
{
    uint32_t start = DHT11_GetCycles();
    uint32_t limit = timeoutUs * DHT11_CYCLES_US;

    while (GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN) != level)
    {
        if (DHT11_ElapsedCycles(start) >= limit)
        {
            return 0;
        }
    }
    return 1;
}

void DHT11_Init(void)
{
    RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);
    DWT_DEMCR |= DWT_TRCENA;
    DWT_CYCCNT = 0;
    DWT_CONTROL |= DWT_CYCCNTENA;
    DHT11_ModeIn();
}

uint8_t DHT11_Read(uint8_t *temp, uint8_t *humi)
{
    uint8_t data[5] = {0};
    uint8_t i;
    uint8_t j;

    DHT11_ModeOut();
    GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
    DHT11_Delay_ms(20);
    DHT11_ModeIn();
    DHT11_Delay_us(30);

    if (!DHT11_WaitFor(0, DHT11_TIMEOUT_US))
    {
        return 1;
    }
    if (!DHT11_WaitFor(1, DHT11_TIMEOUT_US))
    {
        return 2;
    }
    if (!DHT11_WaitFor(0, DHT11_TIMEOUT_US))
    {
        return 3;
    }

    for (i = 0; i < 5; i++)
    {
        for (j = 0; j < 8; j++)
        {
            if (!DHT11_WaitFor(1, DHT11_TIMEOUT_US))
            {
                return 4;
            }
            DHT11_Delay_us(40);
            data[i] = (uint8_t)((data[i] << 1) |
                      (GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN) ? 1 : 0));
            if (i != 4 || j != 7)
            {
                if (!DHT11_WaitFor(0, DHT11_TIMEOUT_US))
                {
                    return 5;
                }
            }
        }
    }

    if (data[4] != (uint8_t)(data[0] + data[1] + data[2] + data[3]))
    {
        return 6;
    }

    *temp = data[2];
    *humi = data[0];
    return 0;
}
