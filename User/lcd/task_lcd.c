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

/* 仪表盘配色（RGB565） */
#define UI_BG           LCD_COLOR_BLACK
#define UI_PANEL        0x08A5
#define UI_HEADER       0x094B
#define UI_BORDER       0x3A2C
#define UI_DIM_ORANGE   0x4220
#define UI_DIM_BLUE     0x1051
#define UI_BAR_BG       0x1107

/* 卡片/数值位置 */
#define TEMP_CARD_Y     52
#define HUMI_CARD_Y     148
#define CARD_X          8
#define CARD_W          224
#define CARD_H          88
#define DIGIT_X         40
#define DIGIT_W         36
#define DIGIT_H         48
#define DIGIT_T         6
#define DIGIT_GAP       6
#define UNIT_X          126
#define BAR_X           16
#define BAR_W           208
#define BAR_H           6

static const uint16_t s_title[] = {0x5F53, 0x524D, 0x73AF, 0x5883, 0};
static const uint16_t s_temp[]  = {0x6E29, 0x5EA6, 0};
static const uint16_t s_humi[]  = {0x6E7F, 0x5EA6, 0};
static const uint16_t s_dht[]   = {0x0044, 0x0048, 0x0054, 0x0031, 0x0031, 0};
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

static uint8_t LCD_StrLen(const uint16_t *s)
{
    uint8_t n = 0;
    while (s[n] != 0)
    {
        n++;
    }
    return n;
}

static void LCD_DrawCard(uint16_t y, uint16_t border)
{
    ILI9341_FillRect(CARD_X, y, CARD_W, CARD_H, UI_PANEL);
    ILI9341_DrawRect(CARD_X, y, CARD_W, CARD_H, 2, border);
}

static void LCD_DrawThermometerIcon(uint16_t y, uint16_t color)
{
    ILI9341_FillRect(18, y + 10, 5, 12, color);
    ILI9341_FillRect(16, y + 20, 9, 9, color);
    ILI9341_FillRect(19, y + 12, 2, 9, LCD_COLOR_WHITE);
}

static void LCD_DrawDropIcon(uint16_t y, uint16_t color)
{
    ILI9341_FillRect(20, y + 8, 3, 3, color);
    ILI9341_FillRect(18, y + 11, 7, 4, color);
    ILI9341_FillRect(16, y + 15, 11, 5, color);
    ILI9341_FillRect(18, y + 20, 7, 3, color);
    ILI9341_FillRect(20, y + 23, 3, 2, color);
}

/* 返回单位符号应绘制的 x 坐标 */
static uint16_t LCD_DrawBigValue(uint16_t y, uint8_t value,
                                 uint16_t onColor, uint16_t offColor)
{
    uint8_t digits[3];
    uint8_t n = 0;
    uint8_t i;
    uint16_t x;

    if (value >= 100)
    {
        digits[n++] = value / 100;
        value %= 100;
    }
    if ((value >= 10) || (n > 0))
    {
        digits[n++] = value / 10;
    }
    digits[n++] = value % 10;

    ILI9341_FillRect(DIGIT_X - 2, y - 2, 132, DIGIT_H + 4, UI_PANEL);
    x = DIGIT_X;
    for (i = 0; i < n; i++)
    {
        ILI9341_DrawBigDigit(x, y, DIGIT_W, DIGIT_H, DIGIT_T,
                             digits[i], onColor, offColor);
        x += DIGIT_W + DIGIT_GAP;
    }
    return x + 2;
}

static void LCD_UpdateSensorValues(void)
{
    uint16_t unitX;

    if ((s_page != PAGE_SENSOR) || !g_dht11Data.valid)
    {
        return;
    }
    if ((s_lastTemp == g_dht11Data.temp) && (s_lastHumi == g_dht11Data.humi))
    {
        return;
    }

    s_lastTemp = g_dht11Data.temp;
    s_lastHumi = g_dht11Data.humi;

    unitX = LCD_DrawBigValue(TEMP_CARD_Y + 26, s_lastTemp,
                             LCD_COLOR_YELLOW, UI_DIM_ORANGE);
    ILI9341_ShowString(unitX, TEMP_CARD_Y + 38, s_unit_c,
                       LCD_COLOR_YELLOW, UI_PANEL);
    ILI9341_DrawProgressBar(BAR_X, TEMP_CARD_Y + 76, BAR_W, BAR_H,
                            s_lastTemp * 2, LCD_COLOR_YELLOW, UI_BAR_BG);

    unitX = LCD_DrawBigValue(HUMI_CARD_Y + 26, s_lastHumi,
                             LCD_COLOR_CYAN, UI_DIM_BLUE);
    ILI9341_ShowString(unitX, HUMI_CARD_Y + 38, s_unit_p,
                       LCD_COLOR_CYAN, UI_PANEL);
    ILI9341_DrawProgressBar(BAR_X, HUMI_CARD_Y + 76, BAR_W, BAR_H,
                            s_lastHumi, LCD_COLOR_CYAN, UI_BAR_BG);
}

static void LCD_DrawButton(uint16_t x, uint16_t w, const uint16_t *text,
                           uint8_t selected)
{
    uint16_t bg = selected ? UI_HEADER : UI_PANEL;
    uint16_t border = selected ? LCD_COLOR_CYAN : UI_BORDER;
    uint16_t fg = selected ? LCD_COLOR_WHITE : 0x9AA8C0;
    uint16_t textX = x + (w - LCD_StrLen(text) * 16) / 2;

    ILI9341_FillRect(x, BTN_Y, w, BTN_H, bg);
    ILI9341_DrawRect(x, BTN_Y, w, BTN_H, 2, border);
    if (selected)
    {
        ILI9341_FillRect(x + 4, BTN_Y + 4, w - 8, 2, LCD_COLOR_CYAN);
    }
    ILI9341_ShowString(textX, BTN_Y + 20, text, fg, bg);
}

static void LCD_DrawHeader(void)
{
    ILI9341_FillRect(0, 0, LCD_WIDTH, 44, UI_HEADER);
    ILI9341_FillRect(0, 42, LCD_WIDTH, 2, LCD_COLOR_CYAN);
    ILI9341_FillRect(10, 10, 4, 24, LCD_COLOR_CYAN);
    ILI9341_ShowString(22, 14, s_title, LCD_COLOR_WHITE, UI_HEADER);
    ILI9341_ShowString(154, 14, s_dht, LCD_COLOR_CYAN, UI_HEADER);
}

static void LCD_DrawButtons(void)
{
    LCD_DrawButton(BTN1_X, BTN1_W, s_btn1, s_page == PAGE_SENSOR);
    LCD_DrawButton(BTN2_X, BTN2_W, s_btn2, s_page == PAGE_CAT);
}

static void LCD_DrawSensorPage(void)
{
    ILI9341_FillRect(0, 44, LCD_WIDTH, BTN_Y - 44, UI_BG);

    LCD_DrawCard(TEMP_CARD_Y, LCD_COLOR_CYAN);
    LCD_DrawThermometerIcon(TEMP_CARD_Y + 8, LCD_COLOR_YELLOW);
    ILI9341_ShowString(32, TEMP_CARD_Y + 8, s_temp, LCD_COLOR_CYAN, UI_PANEL);
    ILI9341_FillRect(BAR_X, TEMP_CARD_Y + 76, BAR_W, BAR_H, UI_BAR_BG);

    LCD_DrawCard(HUMI_CARD_Y, 0x2A7F);
    LCD_DrawDropIcon(HUMI_CARD_Y + 8, LCD_COLOR_CYAN);
    ILI9341_ShowString(32, HUMI_CARD_Y + 8, s_humi, LCD_COLOR_CYAN, UI_PANEL);
    ILI9341_FillRect(BAR_X, HUMI_CARD_Y + 76, BAR_W, BAR_H, UI_BAR_BG);

    s_lastTemp = 0xFF;
    s_lastHumi = 0xFF;
}

static void LCD_DrawCatPage(void)
{
    ILI9341_FillRect(0, 44, LCD_WIDTH, BTN_Y - 44, UI_BG);
    ILI9341_ShowImage(72, 90, g_catImage, CAT_W, CAT_H, 3, LCD_COLOR_BLACK);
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
        /* 放宽判定：屏幕下半部分按左右半屏分区，避免精确按钮框点不中 */
        if (y >= BTN_Y - 50)
        {
            if (x < LCD_WIDTH / 2)
            {
                if (s_page != PAGE_SENSOR)
                {
                    s_page = PAGE_SENSOR;
                    s_needRedraw = 1;
                }
            }
            else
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

        LCD_UpdateSensorValues();
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
