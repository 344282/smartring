#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
本机 HTTP 服务：把 dashboard.html 提供给电脑/手机浏览器

用法：python serve.py [--port 8000]

启动后会打印两个地址：
  电脑：http://127.0.0.1:8000/dashboard.html
  手机：http://<电脑局域网IP>:8000/dashboard.html  （手机和电脑连同一个 WiFi）

看板本身连的是公网 Broker（broker.emqx.io），所以只要手机能打开这个页面就够了。
Windows 首次运行可能弹防火墙提示，请允许"专用网络"访问。
"""

import argparse
import http.server
import os
import socket
import socketserver


def lan_ip():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("8.8.8.8", 80))
        ip = s.getsockname()[0]
    except Exception:
        ip = "127.0.0.1"
    finally:
        s.close()
    return ip


class Handler(http.server.SimpleHTTPRequestHandler):
    def __init__(self, *args, **kwargs):
        super().__init__(*args, directory=os.path.dirname(os.path.abspath(__file__)), **kwargs)

    def log_message(self, fmt, *args):
        pass  # 安静运行


def main():
    parser = argparse.ArgumentParser(description="看板 HTTP 服务（手机/电脑访问）")
    parser.add_argument("--port", type=int, default=8000)
    args = parser.parse_args()

    with socketserver.ThreadingTCPServer(("0.0.0.0", args.port), Handler) as httpd:
        ip = lan_ip()
        print("[SERVER] 看板已启动：")
        print("  电脑: http://127.0.0.1:%d/dashboard.html" % args.port)
        print("  手机: http://%s:%d/dashboard.html  (同一 WiFi)" % (ip, args.port))
        print("[SERVER] Ctrl+C 退出")
        try:
            httpd.serve_forever()
        except KeyboardInterrupt:
            print("\n[SERVER] 已停止")


if __name__ == "__main__":
    main()
