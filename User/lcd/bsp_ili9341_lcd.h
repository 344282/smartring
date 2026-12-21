#ifndef __BSP_ILI9341_LCD_H
#define __BSP_ILI9341_LCD_H

#include "stm32f10x.h"

#define LCD_BL_PORT      GPIOD
#define LCD_BL_PIN       GPIO_Pin_12
#define LCD_BL_CLK       RCC_APB2Periph_GPIOD

#define LCD_RST_PORT     GPIOE
#define LCD_RST_PIN      GPIO_Pin_1
#define LCD_RST_CLK      RCC_APB2Periph_GPIOE

#define LCD_WIDTH        240
#define LCD_HEIGHT       320

#define LCD_CMD_ADDR     ((volatile uint16_t *)0x60000000)
#define LCD_DATA_ADDR    ((volatile uint16_t *)0x60020000)

/* 0x36 MADCTL 显示方向：位6 MX=列镜像，位7 MY=行镜像，位5 MV=横竖屏互换，位3 BGR=颜色顺序
 * 方向逐个排查中，当前试 0x68（D:1，仅 MX 翻转：解决左右镜像、不影响上下）。
 * 备选：0xA8 上下颠倒(D:3)、0xE8 上下+左右镜像(D:2)；红蓝反了去掉 0x08 -> 0x20
 */
#define LCD_MADCTL        0x68

#define LCD_COLOR_BLACK   0x0000
#define LCD_COLOR_WHITE   0xFFFF
#define LCD_COLOR_RED     0xF800
#define LCD_COLOR_GREEN   0x07E0
#define LCD_COLOR_BLUE    0x001F
#define LCD_COLOR_CYAN    0x07FF
#define LCD_COLOR_YELLOW  0xFFE0
#define LCD_COLOR_GRAY    0x8410

void ILI9341_Init(void);
void ILI9341_SetDirection(uint8_t madctl);
void ILI9341_Clear(uint16_t color);
void ILI9341_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void ILI9341_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void ILI9341_DrawChar(uint16_t x, uint16_t y, uint16_t unicode, uint16_t color, uint16_t bg);
void ILI9341_ShowString(uint16_t x, uint16_t y, const uint16_t *str, uint16_t color, uint16_t bg);
void ILI9341_ShowImage(uint16_t x, uint16_t y, const uint16_t *img,
                       uint16_t w, uint16_t h, uint8_t scale, uint16_t transparent);

/* 通用绘图原语（供应用页做仪表盘 UI） */
void ILI9341_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                      uint16_t t, uint16_t color);
void ILI9341_DrawBigDigit(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                          uint8_t t, uint8_t digit,
                          uint16_t onColor, uint16_t offColor);
void ILI9341_DrawProgressBar(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                             uint8_t percent, uint16_t fg, uint16_t bg);

#endif
