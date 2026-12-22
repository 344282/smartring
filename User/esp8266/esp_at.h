/**
  ******************************************************************************
  * @file    esp_at.h
  * @brief   板载 ESP8266 出厂 AT 固件驱动（USART3，无需拆跳帽/烧录模组）
  ******************************************************************************
  */
#ifndef __ESP_AT_H
#define __ESP_AT_H

#include "stm32f10x.h"

/**
 * @brief  复位 ESP8266 并完成 AT 探测 -> 连 WiFi -> 连 TCP -> 进入透传模式
 * @param  ssid  2.4GHz WiFi/热点名称
 * @param  pwd   WiFi 密码
 * @param  host  MQTT Broker 域名
 * @param  port  MQTT Broker 端口
 * @retval 0=成功进入透传；负值=失败阶段：
 *         -1 AT 无响应  -2 CWMODE 失败  -3 WiFi 连接失败
 *         -4 CIPMUX 失败  -5 CIPMODE 失败  -6 TCP 连接失败  -7 CIPSEND 失败
 * @note   成功后 USART3 上即为 TCP 原始字节流，由调用者收发 MQTT 报文。
 */
int8_t ESP_AT_Start(const char *ssid, const char *pwd, const char *host, uint16_t port);

#endif /* __ESP_AT_H */
