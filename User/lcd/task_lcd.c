#include "task_lcd.h"
#include "bsp_ili9341_lcd.h"
#include "rtos_common.h"
#include "FreeRTOS.h"
#include "task.h"

static const uint16_t s_title[] = {0x5F53, 0x524D, 0x73AF, 0x5883, 0};
static const uint16_t s_temp[]  = {0x6E29, 0x5EA6, 0xFF1A, 0};
static const uint16_t s_humi[]  = {0x6E7F, 0x5EA6, 0xFF1A, 0};
static const uint16_t s_unit_c[] = {0x2103, 0};
static const uint16_t s_unit_p[] = {0x0025, 0};

static const uint8_t s_dirTable[4] = {0x28, 0x68, 0xE8, 0xA8};

static uint16_t NumToUnicode(uint8_t value, uint16_t *buf)
{
    uint16_t len = 0;

    if (value >= 100)
    {
        buf[len++] = (uint16_t)('0' + value / 100);
        value %= 100;
        buf[len++] = (uint16_t)('0' + value / 10);
        value %= 10;
    }
    else if (value >= 10)
    {
        buf[len++] = (uint16_t)('0' + value / 10);
        value %= 10;
    }
    buf[len++] = (uint16_t)('0' + value);
    return len;
}

static void LCD_ShowValue(uint16_t x, uint16_t y, uint8_t value,
                          const uint16_t *unit)
{
    uint16_t numBuf[3];
    uint16_t len;

    len = NumToUnicode(value, numBuf);
    ILI9341_FillRect(x, y, 48, 16, LCD_COLOR_BLACK);
    ILI9341_ShowString(x, y, numBuf, LCD_COLOR_YELLOW, LCD_COLOR_BLACK);
    ILI9341_ShowString(x + len * 16, y, unit, LCD_COLOR_YELLOW, LCD_COLOR_BLACK);
}

static void LCD_DrawUI(uint8_t dirIndex)
{
    uint16_t tag[3];

    ILI9341_Clear(LCD_COLOR_BLACK);
    ILI9341_FillRect(0, 0, LCD_WIDTH, 40, LCD_COLOR_BLUE);
    ILI9341_ShowString(40, 12, s_title, LCD_COLOR_WHITE, LCD_COLOR_BLUE);
    ILI9341_ShowString(16, 90,  s_temp, LCD_COLOR_CYAN, LCD_COLOR_BLACK);
    ILI9341_ShowString(16, 150, s_humi, LCD_COLOR_CYAN, LCD_COLOR_BLACK);

    tag[0] = 'D';
    tag[1] = ':';
    tag[2] = (uint16_t)('0' + dirIndex);
    ILI9341_ShowString(60, 220, tag, LCD_COLOR_YELLOW, LCD_COLOR_BLACK);
}

void Task_LCD(void *pvParameters)
{
    uint8_t dirIndex;
    uint8_t tick;
    uint8_t lastTemp;
    uint8_t lastHumi;

    (void)pvParameters;

    ILI9341_Init();

    for (;;)
    {
        for (dirIndex = 0; dirIndex < 4; dirIndex++)
        {
            ILI9341_SetDirection(s_dirTable[dirIndex]);
            LCD_DrawUI(dirIndex);
            lastTemp = 0xFF;
            lastHumi = 0xFF;

            for (tick = 0; tick < 20; tick++)
            {
                if (g_dht11Data.valid)
                {
                    if ((g_dht11Data.temp != lastTemp) || (g_dht11Data.humi != lastHumi))
                    {
                        lastTemp = g_dht11Data.temp;
                        lastHumi = g_dht11Data.humi;
                        LCD_ShowValue(80, 90,  lastTemp, s_unit_c);
                        LCD_ShowValue(80, 150, lastHumi, s_unit_p);
                    }
                }
                vTaskDelay(pdMS_TO_TICKS(200));
            }
        }
    }
}
