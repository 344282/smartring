#ifndef __BSP_DHT11_H
#define __BSP_DHT11_H

#include "stm32f10x.h"

#define DHT11_GPIO_PORT    GPIOE
#define DHT11_GPIO_CLK     RCC_APB2Periph_GPIOE
#define DHT11_GPIO_PIN     GPIO_Pin_6

void    DHT11_Init(void);
uint8_t DHT11_Read(uint8_t *temp, uint8_t *humi);

#endif
