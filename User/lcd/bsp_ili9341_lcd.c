#include "bsp_ili9341_lcd.h"
#include "font_16x16.h"

static void LCD_GPIO_Config(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_GPIOE |
                           RCC_APB2Periph_AFIO, ENABLE);

    gpio.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_7 | GPIO_Pin_11 |
                    GPIO_Pin_12 | GPIO_Pin_14 | GPIO_Pin_15;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOD, &gpio);

    gpio.GPIO_Pin = GPIO_Pin_7 | GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10 |
                    GPIO_Pin_11 | GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
    GPIO_Init(GPIOE, &gpio);

    gpio.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10;
    GPIO_Init(GPIOD, &gpio);

    gpio.GPIO_Pin = LCD_RST_PIN;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(LCD_RST_PORT, &gpio);
}

static void LCD_FSMC_Config(void)
{
    FSMC_NORSRAMInitTypeDef  fsmc;
    FSMC_NORSRAMTimingInitTypeDef timing;

    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_FSMC, ENABLE);

    timing.FSMC_AddressSetupTime      = 0x02;
    timing.FSMC_AddressHoldTime       = 0x00;
    timing.FSMC_DataSetupTime         = 0x05;
    timing.FSMC_BusTurnAroundDuration = 0x00;
    timing.FSMC_CLKDivision           = 0x00;
    timing.FSMC_DataLatency           = 0x00;
    timing.FSMC_AccessMode            = FSMC_AccessMode_B;

    fsmc.FSMC_Bank                 = FSMC_Bank1_NORSRAM1;
    fsmc.FSMC_DataAddressMux        = FSMC_DataAddressMux_Disable;
    fsmc.FSMC_MemoryType            = FSMC_MemoryType_NOR;
    fsmc.FSMC_MemoryDataWidth       = FSMC_MemoryDataWidth_16b;
    fsmc.FSMC_BurstAccessMode       = FSMC_BurstAccessMode_Disable;
    fsmc.FSMC_AsynchronousWait      = FSMC_AsynchronousWait_Disable;
    fsmc.FSMC_WaitSignalPolarity    = FSMC_WaitSignalPolarity_Low;
    fsmc.FSMC_WrapMode              = FSMC_WrapMode_Disable;
    fsmc.FSMC_WaitSignalActive      = FSMC_WaitSignalActive_BeforeWaitState;
    fsmc.FSMC_WriteOperation        = FSMC_WriteOperation_Enable;
    fsmc.FSMC_WaitSignal            = FSMC_WaitSignal_Disable;
    fsmc.FSMC_ExtendedMode          = FSMC_ExtendedMode_Disable;
    fsmc.FSMC_WriteBurst            = FSMC_WriteBurst_Disable;
    fsmc.FSMC_ReadWriteTimingStruct = &timing;
    fsmc.FSMC_WriteTimingStruct     = &timing;

    FSMC_NORSRAMInit(&fsmc);
    FSMC_NORSRAMCmd(FSMC_Bank1_NORSRAM1, ENABLE);
}

static void LCD_WriteCmd(uint16_t cmd)
{
    *LCD_CMD_ADDR = cmd;
}

static void LCD_WriteData(uint16_t data)
{
    *LCD_DATA_ADDR = data;
}

static void LCD_Delay(uint32_t n)
{
    volatile uint32_t i;
    while (n--)
    {
        for (i = 0; i < 0x1000; i++)
        {
        }
    }
}

static void LCD_Reset(void)
{
    GPIO_ResetBits(LCD_RST_PORT, LCD_RST_PIN);
    LCD_Delay(20);
    GPIO_SetBits(LCD_RST_PORT, LCD_RST_PIN);
    LCD_Delay(20);
}

static void LCD_RegInit(void)
{
    LCD_WriteCmd(0xCF);
    LCD_WriteData(0x00); LCD_WriteData(0x83); LCD_WriteData(0X30);

    LCD_WriteCmd(0xED);
    LCD_WriteData(0x64); LCD_WriteData(0x03); LCD_WriteData(0X12); LCD_WriteData(0X81);

    LCD_WriteCmd(0xE8);
    LCD_WriteData(0x85); LCD_WriteData(0x01); LCD_WriteData(0x79);

    LCD_WriteCmd(0xCB);
    LCD_WriteData(0x39); LCD_WriteData(0x2C); LCD_WriteData(0x00); LCD_WriteData(0x34); LCD_WriteData(0x02);

    LCD_WriteCmd(0xF7);
    LCD_WriteData(0x20);

    LCD_WriteCmd(0xEA);
    LCD_WriteData(0x00); LCD_WriteData(0x00);

    LCD_WriteCmd(0xC0);
    LCD_WriteData(0x26);

    LCD_WriteCmd(0xC1);
    LCD_WriteData(0x11);

    LCD_WriteCmd(0xC5);
    LCD_WriteData(0x35); LCD_WriteData(0x3E);

    LCD_WriteCmd(0xC7);
    LCD_WriteData(0xBE);

    LCD_WriteCmd(0x36);
    LCD_WriteData(LCD_MADCTL);

    LCD_WriteCmd(0x3A);
    LCD_WriteData(0x55);

    LCD_WriteCmd(0xB1);
    LCD_WriteData(0x00); LCD_WriteData(0x1B);

    LCD_WriteCmd(0xB6);
    LCD_WriteData(0x0A); LCD_WriteData(0x82);

    LCD_WriteCmd(0xF2);
    LCD_WriteData(0x08);

    LCD_WriteCmd(0x26);
    LCD_WriteData(0x01);

    LCD_WriteCmd(0xE0);
    LCD_WriteData(0x0F); LCD_WriteData(0x1F); LCD_WriteData(0x1C); LCD_WriteData(0x0C);
    LCD_WriteData(0x0F); LCD_WriteData(0x09); LCD_WriteData(0x47); LCD_WriteData(0x78);
    LCD_WriteData(0x48); LCD_WriteData(0x0B); LCD_WriteData(0x13); LCD_WriteData(0x05);
    LCD_WriteData(0x10); LCD_WriteData(0x09); LCD_WriteData(0x00); LCD_WriteData(0x00);

    LCD_WriteCmd(0xE1);
    LCD_WriteData(0x00); LCD_WriteData(0x1E); LCD_WriteData(0x23); LCD_WriteData(0x04);
    LCD_WriteData(0x10); LCD_WriteData(0x06); LCD_WriteData(0x38); LCD_WriteData(0x57);
    LCD_WriteData(0x4F); LCD_WriteData(0x03); LCD_WriteData(0x0D); LCD_WriteData(0x1A);
    LCD_WriteData(0x0E); LCD_WriteData(0x0F); LCD_WriteData(0x0F); LCD_WriteData(0x00);

    LCD_WriteCmd(0x11);
    LCD_Delay(30);

    LCD_WriteCmd(0x29);
    LCD_WriteCmd(0x2C);
}

void ILI9341_Init(void)
{
    LCD_GPIO_Config();
    GPIO_SetBits(LCD_BL_PORT, LCD_BL_PIN);
    LCD_FSMC_Config();
    LCD_Reset();
    LCD_RegInit();
    ILI9341_Clear(LCD_COLOR_BLACK);
}

static void LCD_SetWindow(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    LCD_WriteCmd(0x2A);
    LCD_WriteData(x >> 8); LCD_WriteData(x & 0xFF);
    LCD_WriteData((x + w - 1) >> 8); LCD_WriteData((x + w - 1) & 0xFF);

    LCD_WriteCmd(0x2B);
    LCD_WriteData(y >> 8); LCD_WriteData(y & 0xFF);
    LCD_WriteData((y + h - 1) >> 8); LCD_WriteData((y + h - 1) & 0xFF);
}

void ILI9341_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
    if (x >= LCD_WIDTH || y >= LCD_HEIGHT)
    {
        return;
    }
    LCD_SetWindow(x, y, 1, 1);
    LCD_WriteCmd(0x2C);
    LCD_WriteData(color);
}

void ILI9341_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    uint32_t i;
    uint32_t total;

    if ((x + w > LCD_WIDTH) || (y + h > LCD_HEIGHT))
    {
        return;
    }

    LCD_SetWindow(x, y, w, h);
    LCD_WriteCmd(0x2C);
    total = (uint32_t)w * h;
    for (i = 0; i < total; i++)
    {
        LCD_WriteData(color);
    }
}

void ILI9341_Clear(uint16_t color)
{
    ILI9341_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, color);
}

void ILI9341_SetDirection(uint8_t madctl)
{
    LCD_WriteCmd(0x36);
    LCD_WriteData(madctl);
}

void ILI9341_DrawChar(uint16_t x, uint16_t y, uint16_t unicode, uint16_t color, uint16_t bg)
{
    const Font16x16_TypeDef *font = 0;
    uint16_t i;
    uint8_t row;
    uint8_t col;
    uint16_t bits;

    for (i = 0; i < g_font16x16Count; i++)
    {
        if (g_font16x16[i].unicode == unicode)
        {
            font = &g_font16x16[i];
            break;
        }
    }
    if (font == 0)
    {
        return;
    }

    LCD_SetWindow(x, y, 16, 16);
    LCD_WriteCmd(0x2C);
    for (row = 0; row < 16; row++)
    {
        bits = (uint16_t)((font->data[row * 2] << 8) | font->data[row * 2 + 1]);
        for (col = 0; col < 16; col++)
        {
            LCD_WriteData((bits & (0x8000 >> col)) ? color : bg);
        }
    }
}

void ILI9341_ShowString(uint16_t x, uint16_t y, const uint16_t *str, uint16_t color, uint16_t bg)
{
    while (*str != 0)
    {
        ILI9341_DrawChar(x, y, *str, color, bg);
        x += 16;
        str++;
    }
}

void ILI9341_ShowImage(uint16_t x, uint16_t y, const uint16_t *img,
                       uint16_t w, uint16_t h, uint8_t scale, uint16_t transparent)
{
    uint16_t row;
    uint16_t col;
    uint8_t sy;
    uint16_t color;

    if (scale == 0)
    {
        scale = 1;
    }
    for (row = 0; row < h; row++)
    {
        for (col = 0; col < w; col++)
        {
            color = img[(uint32_t)row * w + col];
            if (color == transparent)
            {
                continue;
            }
            for (sy = 0; sy < scale; sy++)
            {
                ILI9341_FillRect(x + col * scale, y + row * scale + sy,
                                 scale, 1, color);
            }
        }
    }
}

void ILI9341_DrawRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                      uint16_t t, uint16_t color)
{
    if (t == 0)
    {
        t = 1;
    }
    ILI9341_FillRect(x, y, w, t, color);
    ILI9341_FillRect(x, y + h - t, w, t, color);
    ILI9341_FillRect(x, y + t, t, h - 2 * t, color);
    ILI9341_FillRect(x + w - t, y + t, t, h - 2 * t, color);
}

/* 七段数码管：a=bit0 b=bit1 c=bit2 d=bit3 e=bit4 f=bit5 g=bit6 */
void ILI9341_DrawBigDigit(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                          uint8_t t, uint8_t digit,
                          uint16_t onColor, uint16_t offColor)
{
    static const uint8_t segMap[10] = {
        0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
    };
    uint8_t seg;
    uint16_t half;
    uint16_t innerW;

    if (digit > 9)
    {
        return;
    }
    seg = segMap[digit];
    if (t == 0)
    {
        t = 1;
    }
    half = (h - 3 * t) / 2;
    innerW = w - 2 * t;

    /* a 上横 */
    ILI9341_FillRect(x + t, y, innerW, t, (seg & 0x01) ? onColor : offColor);
    /* b 右上竖 */
    ILI9341_FillRect(x + w - t, y + t, t, half, (seg & 0x02) ? onColor : offColor);
    /* c 右下竖 */
    ILI9341_FillRect(x + w - t, y + t + half + t, t, half, (seg & 0x04) ? onColor : offColor);
    /* d 下横 */
    ILI9341_FillRect(x + t, y + h - t, innerW, t, (seg & 0x08) ? onColor : offColor);
    /* e 左下竖 */
    ILI9341_FillRect(x, y + t + half + t, t, half, (seg & 0x10) ? onColor : offColor);
    /* f 左上竖 */
    ILI9341_FillRect(x, y + t, t, half, (seg & 0x20) ? onColor : offColor);
    /* g 中横 */
    ILI9341_FillRect(x + t, y + t + half, innerW, t, (seg & 0x40) ? onColor : offColor);
}

void ILI9341_DrawProgressBar(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                             uint8_t percent, uint16_t fg, uint16_t bg)
{
    uint16_t fill;

    if (percent > 100)
    {
        percent = 100;
    }
    ILI9341_FillRect(x, y, w, h, bg);
    fill = (uint16_t)((uint32_t)w * percent / 100);
    if (fill > 0)
    {
        ILI9341_FillRect(x, y, fill, h, fg);
    }
}
