#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "rtos_common.h"
#include "bsp_usart.h"
#include "bsp_key.h"
#include "bsp_rgbled.h"
#include "bsp_buzzer.h"
#include "bsp_dht11.h"
#include "task_led.h"
#include "task_beep.h"
#include "task_key.h"
#include "task_usart.h"
#include "task_dht11.h"
#include "task_mpu6050.h"
#include "task_lcd.h"
#include "bsp_esp8266.h"
#include "task_esp8266.h"

#define STACK_SIZE     256
#define LCD_STACK_SIZE 512
#define TASK_LED_PRIO  ( tskIDLE_PRIORITY + 2 )
#define TASK_BEEP_PRIO ( tskIDLE_PRIORITY + 2 )
#define TASK_KEY_PRIO  ( tskIDLE_PRIORITY + 3 )
#define TASK_UART_PRIO ( tskIDLE_PRIORITY + 3 )
#define TASK_DHT_PRIO  ( tskIDLE_PRIORITY + 2 )
#define TASK_MPU_PRIO  ( tskIDLE_PRIORITY + 2 )
#define TASK_LCD_PRIO  ( tskIDLE_PRIORITY + 2 )
#define TASK_ESP_PRIO  ( tskIDLE_PRIORITY + 2 )

int main(void)
{
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    USART1_Config();
    KEY_GPIO_Config();
    KEY_EXTI_NVIC_Config();
    RGBLED_GPIO_Config();
    BUZZER_GPIO_Config();
    DHT11_Init();
    ESP8266_GPIO_Config();
    ESP8266_USART_Config();

    g_events    = xEventGroupCreate();
    g_uartMutex = xSemaphoreCreateMutex();

    USART1_SendString("reset\r\n");
    USART1_SendString("FreeRTOS Ready STEP-v1\r\n");

    xTaskCreate(Task_LED,   "LED",   STACK_SIZE, NULL, TASK_LED_PRIO,  NULL);
    xTaskCreate(Task_BEEP,  "BEEP",  STACK_SIZE, NULL, TASK_BEEP_PRIO, NULL);
    xTaskCreate(Task_KEY,   "KEY",   STACK_SIZE, NULL, TASK_KEY_PRIO,  NULL);
    xTaskCreate(Task_USART, "UART",  STACK_SIZE, NULL, TASK_UART_PRIO, NULL);
    xTaskCreate(Task_DHT11, "DHT11", STACK_SIZE, NULL, TASK_DHT_PRIO,  NULL);
    xTaskCreate(Task_MPU6050, "MPU", STACK_SIZE, NULL, TASK_MPU_PRIO, NULL);
    xTaskCreate(Task_LCD,   "LCD",   LCD_STACK_SIZE, NULL, TASK_LCD_PRIO, NULL);
    xTaskCreate(Task_ESP8266, "ESP8266", STACK_SIZE, NULL, TASK_ESP_PRIO, NULL);

    vTaskStartScheduler();

    for (;;)
    {
    }
}
