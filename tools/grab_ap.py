#!/usr/bin/env python3
"""临时把 PC 的 WLAN 连到新主控的配网热点, 抓取 /api/status 与 /api/screen (两页), 然后切回原 Wi-Fi。
用法: python grab_ap.py <AP_SSID> <HOME_SSID> <out_dir>
安全性: finally 中一定会切回 <HOME_SSID>; 另外启动时用后台线程做 25s 兜底恢复。
"""
import sys, os, time, subprocess, urllib.request, threading

AP, HOME, OUT = sys.argv[1], sys.argv[2], sys.argv[3]
os.makedirs(OUT, exist_ok=True)
BASE = "http://192.168.4.1"

def run(cmd):
    p = subprocess.run(cmd, capture_output=True)
    out = p.stdout + p.stderr
    for enc in ("gbk", "utf-8"):
        try:
            return out.decode(enc)
        except Exception:
            pass
    return out.decode("latin1", "replace")

def reconnect(name):
    print(">> connect", name, flush=True)
    print(run(["netsh", "wlan", "connect", f"name={name}", f"ssid={name}", "interface=WLAN"]).strip(), flush=True)

def add_open_profile(ssid):
    xml = f'''<?xml version="1.0"?>
<WLANProfile xmlns="http://www.microsoft.com/networking/WLAN/profile/v1">
  <name>{ssid}</name>
  <SSIDConfig><SSID><name>{ssid}</name></SSID></SSIDConfig>
  <connectionType>ESS</connectionType>
  <connectionMode>manual</connectionMode>
  <MSM><security><authEncryption><authentication>open</authentication><encryption>none</encryption><useOneX>false</useOneX></authEncryption></security></MSM>
</WLANProfile>'''
    path = os.path.join(OUT, "ap_profile.xml")
    with open(path, "w", encoding="utf-8") as f:
        f.write(xml)
    print(run(["netsh", "wlan", "add", "profile", f"filename={path}", "user=current"]).strip(), flush=True)

def fetch(path, timeout=3):
    with urllib.request.urlopen(BASE + path, timeout=timeout) as r:
        return r.read()

restored = threading.Event()
def restore():
    if restored.is_set():
        return
    restored.set()
    reconnect(HOME)

def main():
    add_open_profile(AP)
    try:
        reconnect(AP)
        ok = False
        status = None
        for i in range(30):
            time.sleep(0.7)
            try:
                status = fetch("/api/status", 2)
                ok = True
                break
            except Exception as e:
                if i % 5 == 0:
                    print("  waiting device...", i, e, flush=True)
        if not ok:
            print("device unreachable on", BASE, flush=True)
            return
        open(os.path.join(OUT, "status.json"), "wb").write(status)
        print("status:", status[:300].decode("utf-8", "replace"), flush=True)
        # 两页画布
        open(os.path.join(OUT, "screen_p0.raw"), "wb").write(fetch("/api/screen", 6))
        print("saved page0", flush=True)
        try:
            r = fetch("/api/page?n=1", 4)
            print("page1 resp:", r[:120], flush=True)
        except Exception as e:
            print("set page1 failed", e, flush=True)
        open(os.path.join(OUT, "screen_p1.raw"), "wb").write(fetch("/api/screen", 6))
        print("saved page1", flush=True)
        try:
            fetch("/api/page?n=0", 4)
        except Exception:
            pass
    finally:
        restore()

if __name__ == "__main__":
    # 兜底: 25 秒后无论如何都尝试恢复原 Wi-Fi
    t = threading.Timer(25.0, restore)
    t.daemon = True
    t.start()
    main()
    print("wifi now:", [l.strip() for l in run(["netsh", "wlan", "show", "interfaces"]).splitlines() if "SSID" in l or "状态" in l], flush=True)
