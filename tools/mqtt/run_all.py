#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
一键启动：网关 + 看板 HTTP 服务 + 打开浏览器

用法：
  python run_all.py                    # 自动找串口
  python run_all.py --port COM3
  python run_all.py --device-id bracelet01
  python run_all.py --virtual          # 没插板子，用虚拟设备测试看板

流程：
  1. 启动 gateway.py（读板子串口 → 发公网 Broker）
  2. 启动 serve.py（提供 dashboard.html，手机可访问）
  3. 打开电脑浏览器看板
"""

import argparse
import os
import subprocess
import sys
import time
import webbrowser

HERE = os.path.dirname(os.path.abspath(__file__))
PY = sys.executable


def main():
    p = argparse.ArgumentParser(description="一键启动 MQTT 实时看板")
    p.add_argument("--port", default="auto", help="串口号，默认自动探测")
    p.add_argument("--device-id", default="bracelet01")
    p.add_argument("--http-port", type=int, default=8000)
    p.add_argument("--virtual", action="store_true", help="用虚拟设备代替板子")
    a = p.parse_args()

    procs = []
    try:
        if a.virtual:
            print("[RUN] 启动虚拟设备（无板子模式）...")
            procs.append(subprocess.Popen(
                [PY, os.path.join(HERE, "virtual_device.py"), "--device-id", a.device_id]))
        else:
            print("[RUN] 启动串口网关 ...")
            procs.append(subprocess.Popen(
                [PY, os.path.join(HERE, "gateway.py"), "--port", a.port,
                 "--device-id", a.device_id]))
        time.sleep(1)

        print("[RUN] 启动看板 HTTP 服务 ...")
        procs.append(subprocess.Popen(
            [PY, os.path.join(HERE, "serve.py"), "--port", str(a.http_port)]))
        time.sleep(1.5)

        url = "http://127.0.0.1:%d/dashboard.html" % a.http_port
        print("[RUN] 打开浏览器: " + url)
        webbrowser.open(url)

        print("\n[RUN] 运行中。看板会自动连接公网 Broker。")
        print("[RUN] 手机访问地址见上方 [SERVER] 打印的那一行（同一 WiFi）。")
        print("[RUN] Ctrl+C 退出\n")
        while True:
            time.sleep(1)
    except KeyboardInterrupt:
        print("\n[RUN] 正在停止 ...")
    finally:
        for pr in reversed(procs):
            try:
                pr.terminate()
            except Exception:
                pass
        print("[RUN] 已停止")


if __name__ == "__main__":
    main()
