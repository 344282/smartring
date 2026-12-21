#ifndef __BSP_XPT2046_H
#define __BSP_XPT2046_H

#include "stm32f10x.h"

#define TP_SCREEN_W      240
#define TP_SCREEN_H      320

/* 触摸原始AD值校准范围（触摸左上角/右下角采集，可按串口打印值微调） */
#define TP_X_MIN         300
#define TP_X_MAX         3900
#define TP_Y_MIN         300
#define TP_Y_MAX         3900

/* 触摸方向：实测标定（rawX=屏幕水平、rawY=屏幕垂直，不交换XY） */
#define TP_SWAP_XY       0
#define TP_MIRROR_X      1
#define TP_MIRROR_Y      0

extern uint16_t g_tpRawX;
extern uint16_t g_tpRawY;

void XPT2046_Init(void);
uint8_t XPT2046_Touched(void);
uint8_t XPT2046_Read(uint16_t *x, uint16_t *y);
void XPT2046_ReadRaw(uint16_t *rx, uint16_t *ry);

#endif
