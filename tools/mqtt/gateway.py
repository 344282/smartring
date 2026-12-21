#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
智能手环 MQTT 网关（板子 USB 插电脑 -> 公网 Broker）

数据链路：
  STM32 板子 --串口--> 本脚本 --MQTT--> broker.emqx.io <--MQTT-- 电脑/手机看板

  - 读串口里现有固件的输出：DHT11 Temp:29C Humi:20% / STEP:42
  - 组装 JSON 发布到 smartband/<device>/data
  - 订阅 smartband/<device>/cmd，把 1/2/3/4 写回串口控制 LED/蜂鸣器

依赖：
  python -m pip install paho-mqtt pyserial

用法：
  python gateway.py --port auto
  python gateway.py --port COM3
  python gateway.py --port COM3 --device-id bracelet01

说明：
  - 运行前关闭野火调试助手 / mcuisp，串口同一时间只能被一个程序占用
  - public broker 主题带设备 ID，多个设备请各用不同 --device-id
"""

import argparse
import json
import re
import sys
import threading
import time

import serial
import serial.tools.list_ports
import paho.mqtt.client as mqtt

# 匹配现有固件串口输出（字节正则）
RE_DHT = re.compile(rb"DHT11 Temp:(\d+)C Humi:(\d+)%")
RE_STEP = re.compile(rb"STEP:(\d+)")

CMD_NAME = {"1": "LED 七色循环开", "2": "LED 灭", "3": "蜂鸣器开", "4": "蜂鸣器停"}


def find_serial_port(requested):
    """--port auto 时自动找 USB 串口（优先 CH340/CP210 等）。"""
    if requested and requested.lower() != "auto":
        return requested
    ports = list(serial.tools.list_ports.comports())
    if not ports:
        return None
    for p in ports:
        text = (p.device or "") + " " + (p.description or "") + " " + (p.manufacturer or "")
        if any(k in text.upper() for k in ("CH340", "CH341", "CP210", "FTDI", "USB-SERIAL", "USB SERIAL")):
            return p.device
    return ports[0].device


class Gateway:
    def __init__(self, port, baudrate, broker, broker_port, device_id):
        self.port = port
        self.baudrate = baudrate
        self.broker = broker
        self.broker_port = broker_port
        self.device_id = device_id

        self.topic_data = "smartband/%s/data" % device_id
        self.topic_cmd = "smartband/%s/cmd" % device_id
        self.topic_status = "smartband/%s/status" % device_id
        self.topic_ack = "smartband/%s/ack" % device_id

        # 缓存最新状态：温湿度与步数分开到达，合并后一起发布
        self.state = {"temp": None, "humi": None, "steps": 0}
        self.state_lock = threading.Lock()
        self.ser = None
        self.connected = False

        self.client = mqtt.Client(
            mqtt.CallbackAPIVersion.VERSION2,
            client_id="pc-gw-%s-%d" % (device_id, int(time.time())),
        )
        self.client.on_connect = self._on_connect
        self.client.on_disconnect = self._on_disconnect
        self.client.on_message = self._on_message
        self.client.will_set(self.topic_status, "offline", qos=0, retain=True)

    # ---------- MQTT 回调 ----------
    def _on_connect(self, client, userdata, flags, reason_code, properties):
        if reason_code == 0:
            self.connected = True
            print("[MQTT] 已连接 %s:%d" % (self.broker, self.broker_port))
            client.subscribe(self.topic_cmd, qos=0)
            client.publish(self.topic_status, "online", qos=0, retain=True)
            print("[MQTT] 数据主题 %s" % self.topic_data)
            print("[MQTT] 命令主题 %s" % self.topic_cmd)
        else:
            print("[MQTT] 连接失败 reason_code=%s" % reason_code)

    def _on_disconnect(self, client, userdata, flags, reason_code, properties):
        self.connected = False
        print("[MQTT] 连接断开 reason_code=%s (自动重连中)" % reason_code)

    def _on_message(self, client, userdata, msg):
        cmd = msg.payload.decode(errors="ignore").strip()
        print("[CMD] 收到命令: %s" % cmd)
        if cmd not in ("1", "2", "3", "4"):
            print("[CMD] 忽略无效命令 (仅支持 1/2/3/4)")
            return
        if self.ser and self.ser.is_open:
            self.ser.write(cmd.encode("ascii"))
            print("[CMD] 已写回串口: %s" % cmd)
            self.client.publish(
                self.topic_ack,
                json.dumps({"cmd": cmd, "action": CMD_NAME[cmd]}),
                qos=0,
            )
        else:
            print("[CMD] 串口未打开, 命令丢弃")

    # ---------- 数据上行 ----------
    def publish_state(self, force=False):
        with self.state_lock:
            temp = self.state["temp"]
            humi = self.state["humi"]
            steps = self.state["steps"]
        if temp is None or humi is None:
            return  # 还没拿到完整温湿度，先等
        payload = json.dumps({"temp": temp, "humi": humi, "steps": steps})
        self.client.publish(self.topic_data, payload, qos=0)
        if force:
            print("[UP] %s -> %s" % (self.topic_data, payload))

    # ---------- 串口线程 ----------
    def serial_thread(self):
        buf = b""
        while True:
            if not self.ser or not self.ser.is_open:
                time.sleep(0.2)
                continue
            try:
                data = self.ser.read(self.ser.in_waiting or 1)
            except Exception as exc:
                print("[SER] 读取异常: %s (重试)" % exc)
                time.sleep(0.5)
                continue
            if not data:
                continue

            buf += data
            while b"\n" in buf:
                line, buf = buf.split(b"\n", 1)
                line = line.strip()

                m = RE_DHT.search(line)
                if m:
                    with self.state_lock:
                        self.state["temp"] = int(m.group(1))
                        self.state["humi"] = int(m.group(2))
                    self.publish_state(force=True)
                    continue

                m = RE_STEP.search(line)
                if m:
                    with self.state_lock:
                        self.state["steps"] = int(m.group(1))
                    self.publish_state(force=True)

            if len(buf) > 4096:
                buf = buf[-1024:]

    # ---------- 主流程 ----------
    def run(self):
        port = find_serial_port(self.port)
        if not port:
            print("[SER] 没找到串口设备，请检查 USB 线是否插好，或用 --port COMx 指定")
            sys.exit(1)
        try:
            self.ser = serial.Serial(port, self.baudrate, timeout=0.1)
            print("[SER] 已打开 %s @ %d" % (port, self.baudrate))
        except Exception as exc:
            print("[SER] 打开 %s 失败: %s" % (port, exc))
            print("提示: 先关闭野火调试助手 / mcuisp，串口只能被一个程序占用")
            sys.exit(1)

        threading.Thread(target=self.serial_thread, daemon=True).start()

        self.client.connect_async(self.broker, self.broker_port, keepalive=60)
        self.client.loop_start()

        print("[*] 网关运行中，Ctrl+C 退出")
        try:
            while True:
                time.sleep(1)
        except KeyboardInterrupt:
            print("\n[*] 正在退出...")
            self.client.publish(self.topic_status, "offline", qos=0, retain=True)
            time.sleep(0.3)
            self.client.loop_stop()
            try:
                self.ser.close()
            except Exception:
                pass
            print("[*] 已退出")


def main():
    parser = argparse.ArgumentParser(description="智能手环 MQTT 网关（串口 -> 公网 Broker）")
    parser.add_argument("--port", default="auto", help="串口号，默认 auto 自动探测")
    parser.add_argument("--baud", type=int, default=115200, help="波特率，默认 115200")
    parser.add_argument("--broker", default="broker.emqx.io", help="公网 MQTT Broker")
    parser.add_argument("--broker-port", type=int, default=1883, help="Broker TCP 端口")
    parser.add_argument("--device-id", default="bracelet01", help="设备 ID，用于拼主题")
    args = parser.parse_args()
    Gateway(args.port, args.baud, args.broker, args.broker_port, args.device_id).run()


if __name__ == "__main__":
    main()
