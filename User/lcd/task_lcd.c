#include "task_lcd.h"
#include "bsp_ili9341_lcd.h"
#include "bsp_xpt2046.h"
#include "cat_image.h"
#include "rtos_common.h"
#include "FreeRTOS.h"
#include "task.h"

#define BTN_Y        250
#define BTN_H        56
#define BTN1_X       8
#define BTN1_W       108
#define BTN2_X       124
#define BTN2_W       108

static const uint16_t s_title[] = {0x5F53, 0x524D, 0x73AF, 0x5883, 0};
static const uint16_t s_temp[]  = {0x6E29, 0x5EA6, 0xFF1A, 0};
static const uint16_t s_humi[]  = {0x6E7F, 0x5EA6, 0xFF1A, 0};
static const uint16_t s_unit_c[] = {0x2103, 0};
static const uint16_t s_unit_p[] = {0x0025, 0};
static const uint16_t s_btn1[]  = {0x6E29, 0x6E7F, 0x5EA6, 0};
static const uint16_t s_btn2[]  = {0x5C0F, 0x732B, 0};

typedef enum
{
    PAGE_SENSOR = 0,
    PAGE_CAT
} PageType;

static PageType s_page = PAGE_SENSOR;
static uint8_t s_lastTemp;
static uint8_t s_lastHumi;
static uint8_t s_needRedraw;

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

static void LCD_DrawButton(uint16_t x, uint16_t w, const uint16_t *text,
                           uint8_t selected)
{
    uint16_t bg = selected ? LCD_COLOR_BLUE : LCD_COLOR_GRAY;
    uint16_t fg = selected ? LCD_COLOR_WHITE : LCD_COLOR_BLACK;

    ILI9341_FillRect(x, BTN_Y, w, BTN_H, bg);
    ILI9341_ShowString(x + (w - 32) / 2, BTN_Y + 20, text, fg, bg);
}

static void LCD_DrawHeader(void)
{
    ILI9341_FillRect(0, 0, LCD_WIDTH, 40, LCD_COLOR_BLUE);
    ILI9341_ShowString(40, 12, s_title, LCD_COLOR_WHITE, LCD_COLOR_BLUE);
}

static void LCD_DrawButtons(void)
{
    LCD_DrawButton(BTN1_X, BTN1_W, s_btn1, s_page == PAGE_SENSOR);
    LCD_DrawButton(BTN2_X, BTN2_W, s_btn2, s_page == PAGE_CAT);
}

static void LCD_DrawSensorPage(void)
{
    ILI9341_FillRect(0, 40, LCD_WIDTH, BTN_Y - 40, LCD_COLOR_BLACK);
    ILI9341_ShowString(16, 90,  s_temp, LCD_COLOR_CYAN, LCD_COLOR_BLACK);
    ILI9341_ShowString(16, 150, s_humi, LCD_COLOR_CYAN, LCD_COLOR_BLACK);
    s_lastTemp = 0xFF;
    s_lastHumi = 0xFF;
}

static void LCD_DrawCatPage(void)
{
    ILI9341_FillRect(0, 40, LCD_WIDTH, BTN_Y - 40, LCD_COLOR_BLACK);
    ILI9341_ShowImage(72, 70, g_catImage, CAT_W, CAT_H, 3, LCD_COLOR_BLACK);
}

static void LCD_RefreshPage(void)
{
    LCD_DrawHeader();
    if (s_page == PAGE_SENSOR)
    {
        LCD_DrawSensorPage();
    }
    else
    {
        LCD_DrawCatPage();
    }
    LCD_DrawButtons();
}

static void LCD_SendU16(uint16_t value)
{
    char buf[5];
    uint8_t i = 0;
    uint8_t j;

    if (value >= 10000) buf[i++] = (char)('0' + value / 10000);
    if (value >= 1000)  buf[i++] = (char)('0' + (value / 1000) % 10);
    if (value >= 100)   buf[i++] = (char)('0' + (value / 100) % 10);
    if (value >= 10)    buf[i++] = (char)('0' + (value / 10) % 10);
    buf[i++] = (char)('0' + value % 10);

    for (j = 0; j < i; j++)
    {
        RTOS_UART_SendByte(buf[j]);
    }
}

static void LCD_DebugTouch(uint16_t x, uint16_t y)
{
    RTOS_UART_SendString("TP rawX=");
    LCD_SendU16(g_tpRawX);
    RTOS_UART_SendString(" rawY=");
    LCD_SendU16(g_tpRawY);
    RTOS_UART_SendString(" mapX=");
    LCD_SendU16(x);
    RTOS_UART_SendString(" mapY=");
    LCD_SendU16(y);
    RTOS_UART_SendString("\r\n");
}

static void LCD_HandleTouch(void)
{
    uint16_t x;
    uint16_t y;

    if (XPT2046_Read(&x, &y))
    {
        LCD_DebugTouch(x, y);
        if ((y >= BTN_Y) && (y < BTN_Y + BTN_H))
        {
            if ((x >= BTN1_X) && (x < BTN1_X + BTN1_W))
            {
                if (s_page != PAGE_SENSOR)
                {
                    s_page = PAGE_SENSOR;
                    s_needRedraw = 1;
                }
            }
            else if ((x >= BTN2_X) && (x < BTN2_X + BTN2_W))
            {
                if (s_page != PAGE_CAT)
                {
                    s_page = PAGE_CAT;
                    s_needRedraw = 1;
                }
            }
        }
    }
}

void Task_LCD(void *pvParameters)
{
    uint8_t lastPressed;

    (void)pvParameters;

    ILI9341_Init();
    XPT2046_Init();
    s_needRedraw = 1;
    lastPressed = 0;

    for (;;)
    {
        if (XPT2046_Touched())
        {
            if (!lastPressed)
            {
                vTaskDelay(pdMS_TO_TICKS(30));
                LCD_HandleTouch();
            }
            lastPressed = 1;
        }
        else
        {
            lastPressed = 0;
        }

        if (s_needRedraw)
        {
            LCD_RefreshPage();
            s_needRedraw = 0;
        }

        if ((s_page == PAGE_SENSOR) && g_dht11Data.valid)
        {
            if ((g_dht11Data.temp != s_lastTemp) || (g_dht11Data.humi != s_lastHumi))
            {
                s_lastTemp = g_dht11Data.temp;
                s_lastHumi = g_dht11Data.humi;
                LCD_ShowValue(80, 90,  s_lastTemp, s_unit_c);
                LCD_ShowValue(80, 150, s_lastHumi, s_unit_p);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
