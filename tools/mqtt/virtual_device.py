#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
虚拟设备（没插板子时测试看板用）

发布和真实网关完全一样的 JSON 到公网 Broker，订阅 cmd 回 ack：
  smartband/<id>/data   {"temp":29,"humi":50,"steps":42}
  smartband/<id>/cmd    1/2/3/4
  smartband/<id>/status online/offline
  smartband/<id>/ack    {"cmd":"1","action":"LED 七色循环开"}

用法：python virtual_device.py [--device-id bracelet01] [--period 2]
"""

import argparse
import json
import random
import time

import paho.mqtt.client as mqtt

CMD_NAME = {"1": "LED 七色循环开", "2": "LED 灭", "3": "蜂鸣器开", "4": "蜂鸣器停"}


class VirtualDevice:
    def __init__(self, broker, port, device_id, period):
        self.device_id = device_id
        self.period = period
        self.topic_data = "smartband/%s/data" % device_id
        self.topic_cmd = "smartband/%s/cmd" % device_id
        self.topic_status = "smartband/%s/status" % device_id
        self.topic_ack = "smartband/%s/ack" % device_id
        self.temp, self.humi, self.steps = 26, 50, 0
        self.led, self.beep = False, False

        self.client = mqtt.Client(
            mqtt.CallbackAPIVersion.VERSION2,
            client_id="virtual-%s-%d" % (device_id, int(time.time())),
        )
        self.client.on_connect = self._on_connect
        self.client.on_message = self._on_message
        self.client.will_set(self.topic_status, "offline", qos=0, retain=True)
        self.broker, self.port = broker, port

    def _on_connect(self, client, userdata, flags, reason_code, properties):
        if reason_code != 0:
            print("[VIRTUAL] 连接失败 code=%s" % reason_code)
            return
        print("[VIRTUAL] 已连接 %s:%d" % (self.broker, self.port))
        client.subscribe(self.topic_cmd, 0)
        client.publish(self.topic_status, "online", qos=0, retain=True)

    def _on_message(self, client, userdata, msg):
        cmd = msg.payload.decode(errors="ignore").strip()
        if cmd not in CMD_NAME:
            return
        if cmd == "1": self.led = True
        elif cmd == "2": self.led = False
        elif cmd == "3": self.beep = True
        elif cmd == "4": self.beep = False
        print("[VIRTUAL] 收到命令 %s -> %s" % (cmd, CMD_NAME[cmd]))
        client.publish(self.topic_ack, json.dumps(
            {"cmd": cmd, "action": CMD_NAME[cmd], "led": self.led, "beep": self.beep}), qos=0)

    def run(self):
        self.client.connect(self.broker, self.port, keepalive=60)
        self.client.loop_start()
        time.sleep(0.5)
        try:
            while True:
                self.temp = max(18, min(38, self.temp + random.choice([-1, 0, 0, 1])))
                self.humi = max(20, min(90, self.humi + random.choice([-2, -1, 0, 1, 2])))
                if random.random() < 0.6:
                    self.steps += random.randint(1, 3)
                payload = json.dumps({"temp": self.temp, "humi": self.humi,
                                      "steps": self.steps, "led": self.led, "beep": self.beep})
                self.client.publish(self.topic_data, payload, qos=0)
                print("[VIRTUAL] UP %s -> %s" % (self.topic_data, payload))
                time.sleep(self.period)
        except KeyboardInterrupt:
            print("\n[VIRTUAL] 退出")
            self.client.publish(self.topic_status, "offline", qos=0, retain=True)
            time.sleep(0.2)
            self.client.loop_stop()
            self.client.disconnect()


def main():
    p = argparse.ArgumentParser(description="虚拟手环设备（无板子测试看板）")
    p.add_argument("--broker", default="broker.emqx.io")
    p.add_argument("--port", type=int, default=1883)
    p.add_argument("--device-id", default="bracelet01")
    p.add_argument("--period", type=float, default=2.0)
    a = p.parse_args()
    VirtualDevice(a.broker, a.port, a.device_id, a.period).run()


if __name__ == "__main__":
    main()
