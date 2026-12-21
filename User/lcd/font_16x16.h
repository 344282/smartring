#ifndef __FONT_16X16_H
#define __FONT_16X16_H

#include "stm32f10x.h"

typedef struct {
    uint16_t unicode;
    uint8_t  data[32];
} Font16x16_TypeDef;

extern const Font16x16_TypeDef g_font16x16[];
extern const uint16_t g_font16x16Count;

#endif
