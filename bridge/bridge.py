#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
光伏智控 开放 API -> 局域网纯文本桥 (仅依赖 Python 标准库)

数据流: 光伏智控 API (HTTPS + X-API-Key) -> 本脚本 -> http://<本机IP>:8080/data -> ESP32-C3

环境变量:
  SOLAR_API_KEY    必填  开放 API 密钥, sk_ 开头
  SOLAR_DEVICE_ID  必填  设备 ID
  SOLAR_BASE       可选  默认 https://api.solarahorizon.cn
                        海外服务器用 https://esa-api.solarahorizon.cn
  BRIDGE_PORT      可选  默认 8080
  BRIDGE_TOKEN     可选  设置后 /data /json /raw 需带 ?token=xxx
  POLL_INTERVAL    可选  默认 30 秒
  FIELDS           可选  "屏幕名=字段路径,屏幕名2=字段路径2"
                         例: "P=pv_power,E=energy_total,SOC=battery.soc"
                         不填则自动取前 6 个数值字段
  MAX_FIELDS       可选  默认 6

接口:
  GET /data   纯文本, 每行 key=value (给 ESP32-C3 解析)
  GET /json   归一化后的 JSON
  GET /raw    上游原始返回 (用来确认字段名)
  GET /healthz 健康检查 (不需要 token)

用法:
  Windows:  set SOLAR_API_KEY=sk_xxx && set SOLAR_DEVICE_ID=xxx && python bridge.py
  Linux:    SOLAR_API_KEY=sk_xxx SOLAR_DEVICE_ID=xxx python3 bridge.py
"""

import json
import os
import sys
import threading
import time
import urllib.error
import urllib.parse
import urllib.request
from datetime import datetime
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

API_KEY = os.environ.get("SOLAR_API_KEY", "").strip()
DEVICE_ID = os.environ.get("SOLAR_DEVICE_ID", "").strip()
BASE = os.environ.get("SOLAR_BASE", "https://api.solarahorizon.cn").rstrip("/")
PORT = int(os.environ.get("BRIDGE_PORT", "8080"))
TOKEN = os.environ.get("BRIDGE_TOKEN", "").strip()
POLL_INTERVAL = max(5, int(os.environ.get("POLL_INTERVAL", "30")))
MAX_FIELDS = max(1, int(os.environ.get("MAX_FIELDS", "6")))

FIELDS_RAW = os.environ.get("FIELDS", "").strip()
FIELDS = []  # [(label, path)]
for item in FIELDS_RAW.split(","):
    item = item.strip()
    if not item:
        continue
    if "=" in item:
        label, path = item.split("=", 1)
        FIELDS.append((label.strip(), path.strip()))
    else:
        FIELDS.append((item, item))

LOCK = threading.Lock()
STATE = {
    "ok": False,          # 最近一次拉取是否成功
    "updated": 0.0,       # 最近一次成功拉取的 unix 时间
    "error": "starting",  # 最近一次错误
    "raw": None,          # 上游 data.data 原始对象
    "fields": [],         # [(label, value_str)]
}


def log(msg):
    print(f"[{datetime.now().strftime('%H:%M:%S')}] {msg}", flush=True)


def flatten(obj, prefix=""):
    """把嵌套 dict 拍平成 {'a.b': value}，跳过 list 和长字符串"""
    out = {}
    if isinstance(obj, dict):
        for k, v in obj.items():
            key = f"{prefix}.{k}" if prefix else str(k)
            if isinstance(v, dict):
                out.update(flatten(v, key))
            elif isinstance(v, (int, float, bool)):
                out[key] = v
            elif isinstance(v, str) and len(v) <= 24:
                out[key] = v
    return out


def fmt_value(v):
    if isinstance(v, bool):
        return "1" if v else "0"
    if isinstance(v, int):
        return str(v)
    if isinstance(v, float):
        if v == int(v) and abs(v) < 1e15:
            return str(int(v))
        return f"{v:.2f}".rstrip("0").rstrip(".")
    return str(v).replace("\n", " ").strip()[:20]


def pick_fields(data):
    """按 FIELDS 配置取字段；没配则自动取前 MAX_FIELDS 个数值字段"""
    if not isinstance(data, dict) or not data:
        return []
    flat = flatten(data)
    if FIELDS:
        picked = []
        for label, path in FIELDS:
            if path in flat:
                picked.append((label, fmt_value(flat[path])))
            elif path in data and not isinstance(data[path], (dict, list)):
                picked.append((label, fmt_value(data[path])))
        return picked
    picked, used = [], set()
    for k, v in flat.items():
        if isinstance(v, bool) or not isinstance(v, (int, float)):
            continue
        name = k.split(".")[-1][:14] or "v"
        if name in used:  # 不同分组下同名字段加前缀区分
            name = (k.replace(".", "_"))[-14:]
        used.add(name)
        picked.append((name, fmt_value(v)))
        if len(picked) >= MAX_FIELDS:
            break
    if not picked:  # 没有数值字段就退而求其次显示文本字段
        for k, v in flat.items():
            picked.append((k.split(".")[-1][:14] or "v", fmt_value(v)))
            if len(picked) >= MAX_FIELDS:
                break
    return picked


def fetch_once():
    url = f"{BASE}/open/devices/{urllib.parse.quote(DEVICE_ID, safe='')}/data"
    req = urllib.request.Request(
        url,
        headers={
            "X-API-Key": API_KEY,
            "Accept": "application/json",
            "User-Agent": "solar-bridge/1.0",
        },
        method="GET",
    )
    try:
        with urllib.request.urlopen(req, timeout=15) as resp:
            body = resp.read().decode("utf-8", errors="replace")
        payload = json.loads(body)
    except urllib.error.HTTPError as e:
        detail = ""
        try:
            detail = e.read().decode("utf-8", errors="replace")[:200]
        except Exception:
            pass
        hint = {
            401: "密钥无效或未提供",
            403: "非高级会员/会员已过期/账户被暂停",
            404: "设备不存在或不在你的账号下",
        }.get(e.code, "上游返回错误")
        raise RuntimeError(f"HTTP {e.code}: {hint} {detail}".strip())
    except urllib.error.URLError as e:
        raise RuntimeError(f"网络错误: {e.reason}")
    except json.JSONDecodeError:
        raise RuntimeError("上游返回的不是 JSON")

    if payload.get("code") != 200:
        raise RuntimeError(f"业务码 {payload.get('code')}: {payload.get('message', '')}")

    data = (payload.get("data") or {}).get("data") or {}
    if not isinstance(data, dict):
        data = {}
    fields = pick_fields(data)
    with LOCK:
        STATE["ok"] = True
        STATE["updated"] = time.time()
        STATE["error"] = ""
        STATE["raw"] = data
        STATE["fields"] = fields
    log(f"拉取成功, {len(fields)} 个字段: " + ", ".join(f"{k}={v}" for k, v in fields))


def poll_loop():
    while True:
        if API_KEY and DEVICE_ID:
            try:
                fetch_once()
            except Exception as e:
                with LOCK:
                    STATE["ok"] = False
                    STATE["error"] = str(e)
                log(f"拉取失败: {e}")
        time.sleep(POLL_INTERVAL)


def render_text():
    with LOCK:
        ok, updated, err, fields = STATE["ok"], STATE["updated"], STATE["error"], list(STATE["fields"])
    now = time.time()
    age = int(now - updated) if updated else -1
    lines = [
        f"status={'ok' if ok else 'err'}",
        f"age={age}",
        f"time={datetime.fromtimestamp(now).strftime('%H:%M:%S')}",
    ]
    if not ok and err:
        lines.append(f"err={err[:60]}")
    for k, v in fields:
        lines.append(f"{k}={v}")
    return "\n".join(lines) + "\n"


class Handler(BaseHTTPRequestHandler):
    server_version = "SolarBridge/1.0"

    def log_message(self, fmt, *args):  # 静默默认访问日志
        pass

    def _authorized(self):
        if not TOKEN:
            return True
        q = urllib.parse.urlparse(self.path).query
        if urllib.parse.parse_qs(q).get("token", [""])[0] == TOKEN:
            return True
        return self.headers.get("X-Token", "") == TOKEN

    def _send(self, code, ctype, body: bytes):
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        path = urllib.parse.urlparse(self.path).path
        if path == "/healthz":
            return self._send(200, "text/plain; charset=utf-8", b"ok\n")
        if path not in ("/data", "/json", "/raw"):
            return self._send(404, "text/plain; charset=utf-8", b"not found\n")
        if not self._authorized():
            return self._send(401, "text/plain; charset=utf-8", b"unauthorized\n")
        if path == "/data":
            return self._send(200, "text/plain; charset=utf-8", render_text().encode("utf-8"))
        with LOCK:
            snapshot = {
                "ok": STATE["ok"],
                "updated": STATE["updated"],
                "error": STATE["error"],
                "fields": STATE["fields"],
            }
            raw = STATE["raw"]
        if path == "/json":
            return self._send(200, "application/json; charset=utf-8",
                              json.dumps(snapshot, ensure_ascii=False).encode("utf-8"))
        return self._send(200, "application/json; charset=utf-8",
                          json.dumps({"raw": raw, "fields": snapshot["fields"]},
                                     ensure_ascii=False, indent=2).encode("utf-8"))


def main():
    if not API_KEY or not DEVICE_ID:
        log("缺少 SOLAR_API_KEY 或 SOLAR_DEVICE_ID，仍会启动但不会拉取上游数据")
    log(f"上游: {BASE}  设备: {DEVICE_ID or '(未设置)'}  轮询: {POLL_INTERVAL}s  端口: {PORT}")
    if API_KEY and DEVICE_ID:
        try:
            fetch_once()
        except Exception as e:
            with LOCK:
                STATE["ok"] = False
                STATE["error"] = str(e)
            log(f"首次拉取失败: {e}")
        threading.Thread(target=poll_loop, daemon=True).start()
    srv = ThreadingHTTPServer(("0.0.0.0", PORT), Handler)
    log(f"桥已启动: http://0.0.0.0:{PORT}/data   (/raw 看原始字段, /json 看归一化结果)")
    try:
        srv.serve_forever()
    except KeyboardInterrupt:
        log("退出")


if __name__ == "__main__":
    main()
