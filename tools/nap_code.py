# -*- coding: utf-8 -*-
"""Build rồi nạp code cho ESP32. Bấm đúp NAP_CODE.bat ở thư mục project để chạy file này.

  NAP_CODE.bat         tự chọn: thấy ESP32 trên WiFi thì nạp qua WiFi, không thấy thì nạp qua cáp USB
  NAP_CODE.bat wifi    chỉ nạp qua WiFi
  NAP_CODE.bat usb     chỉ nạp qua cáp USB

Chỉ dùng thư viện có sẵn của Python. Phần nhận trên ESP32: src/ota.cpp.
"""
import hashlib
import http.client
import json
import os
import re
import secrets
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FIRMWARE = os.path.join(ROOT, ".pio", "build", "esp32doit-devkit-v1", "firmware.bin")
SECRET = os.path.join(ROOT, "include", "ota_secret.h")
IP_FILE = os.path.join(ROOT, "tools", "ip_esp32.txt")   # IP lần trước, dùng khi Windows không tìm được pidmotor.local
PORT = 80


class NapLoi(Exception):
    pass


# ------------------------- Mật khẩu nạp -------------------------
def mat_khau():
    """Đọc mật khẩu nạp trong include/ota_secret.h, chưa có thì tự tạo ngẫu nhiên."""
    if not os.path.exists(SECRET):
        with open(SECRET, "w", encoding="utf-8", newline="\n") as f:
            f.write("#pragma once\n// Mật khẩu nạp code qua WiFi, tự tạo ngẫu nhiên. Không gửi file này cho người khác.\n"
                    "// Đổi hoặc mất file này thì phải nạp lại 1 lần bằng cáp USB.\n"
                    '#define OTA_PASS "%s"\n' % secrets.token_hex(12))
        print("Đã tạo mật khẩu nạp qua WiFi (include/ota_secret.h).")
    m = re.search(r'#define\s+OTA_PASS\s+"([^"]+)"', open(SECRET, encoding="utf-8").read())
    if not m:
        raise NapLoi("File include/ota_secret.h bị hỏng. Xoá file đó rồi nạp lại bằng cáp USB.")
    return m.group(1)


# ------------------------- Nói chuyện với ESP32 -------------------------
def hoi_esp(host, timeout=4):
    """Trả về (thông tin /otainfo, IP thật). None = không có ESP32 ở đó. {} = có ESP32 nhưng bản cũ chưa nạp được qua WiFi."""
    c = http.client.HTTPConnection(host, PORT, timeout=timeout)
    try:
        c.request("GET", "/otainfo")
        ip = c.sock.getpeername()[0]
        r = c.getresponse()
        body = r.read()
        if r.status != 200:
            return {}, ip
        info = json.loads(body)
        return (info, ip) if info.get("ota") == 1 else (None, None)
    except (OSError, ValueError, http.client.HTTPException):
        return None, None
    finally:
        c.close()


def tim_esp():
    ds = []
    if os.path.exists(IP_FILE):
        ds.append(open(IP_FILE, encoding="utf-8").read().strip())
    ds += ["pidmotor.local", "192.168.4.1"]
    cu = False
    for host in ds:
        if not host:
            continue
        print("  Tìm ESP32 ở %s ..." % host, end=" ", flush=True)
        info, ip = hoi_esp(host)
        if info:
            print("thấy (%s)" % ip)
            with open(IP_FILE, "w", encoding="utf-8") as f:
                f.write(ip)
            return ip, info
        print("không có" if info is None else "có, nhưng chưa có phần nạp qua WiFi")
        cu = cu or info == {}
    if cu:
        print("  Bản đang chạy trên ESP32 chưa nạp được qua WiFi. Nạp bằng cáp USB 1 lần, từ lần sau dùng WiFi.")
    return None, None


def md5(s):
    return hashlib.md5(s if isinstance(s, bytes) else s.encode()).hexdigest()


def digest(header, method, uri, pw):
    p = dict(re.findall(r'(\w+)="([^"]*)"', header))
    cnonce = secrets.token_hex(8)
    h1, h2 = md5("admin:%s:%s" % (p["realm"], pw)), md5("%s:%s" % (method, uri))
    resp = md5("%s:%s:00000001:%s:auth:%s" % (h1, p["nonce"], cnonce, h2))
    return ('Digest username="admin", realm="%s", nonce="%s", uri="%s", qop=auth, nc=00000001, cnonce="%s", '
            'response="%s", opaque="%s"' % (p["realm"], p["nonce"], uri, cnonce, resp, p["opaque"]))


def goi(ip, method, headers=None, body=None, timeout=10):
    c = http.client.HTTPConnection(ip, PORT, timeout=timeout)
    try:
        c.putrequest(method, "/ota")
        for k, v in (headers or {}).items():
            c.putheader(k, v)
        if body is not None:
            c.putheader("Content-Type", "application/octet-stream")
            c.putheader("Content-Length", str(len(body)))
        c.endheaders()
        if body is not None:
            for i in range(0, len(body), 4096):
                c.send(body[i:i + 4096])
                n = min(i + 4096, len(body))
                print("\r  Đang nạp %3d%%  (%d / %d KB)" % (100 * n // len(body), n // 1024, len(body) // 1024),
                      end="", flush=True)
            print()
        r = c.getresponse()
        return r.status, r.getheader("WWW-Authenticate") or "", r.read().decode("utf-8", "replace")
    finally:
        c.close()


def nap_wifi(ip, pw):
    data = open(FIRMWARE, "rb").read()
    sha = data[0xB0:0xB8].hex()                 # mã bản build, ESP32 báo lại ở /otainfo
    for lan in range(1, 4):
        try:
            st, chal, _ = goi(ip, "GET")
            if st != 401:
                raise NapLoi("ESP32 trả lời lạ (mã %d)." % st)
            if goi(ip, "GET", {"Authorization": digest(chal, "GET", "/ota", pw)})[0] != 200:
                raise NapLoi("Sai mật khẩu nạp: ESP32 đang giữ mật khẩu khác với include/ota_secret.h. "
                             "Cắm cáp USB và chạy  NAP_CODE.bat usb  một lần.")
            print("  Động cơ và bơm sẽ dừng trong lúc nạp.")
            st, _, msg = goi(ip, "POST", {"Authorization": digest(chal, "POST", "/ota", pw), "X-MD5": md5(data)},
                             data, timeout=30)
            if st == 200:
                break
            if "Size" in msg or "Space" in msg:    # bảng chia flash cũ (1,25 MB), chỉ cáp USB mới đổi được
                raise NapLoi("Bản mới lớn hơn vùng code cũ trên ESP32. Cắm cáp USB và chạy  NAP_CODE.bat usb  một lần, "
                             "từ lần sau lại nạp qua WiFi được. ESP32 vẫn giữ code cũ.")
            loi = "ESP32 báo: %s" % (msg or st)
        except (OSError, http.client.HTTPException) as e:
            print()
            loi = "mất kết nối (%s)" % e
        print("  Lần %d chưa được, %s" % (lan, loi))
        time.sleep(4)
    else:
        raise NapLoi("Nạp qua WiFi không được sau 3 lần. ESP32 vẫn giữ code cũ. Lại gần router hơn hoặc dùng cáp USB.")

    print("  Đã gửi xong, chờ ESP32 khởi động lại (khoảng 20 giây)...")
    het, thay = time.time() + 75, False
    while time.time() < het:
        time.sleep(2)
        info, _ = hoi_esp(ip, 3)
        if not info:
            continue
        if info["sha"] == sha:
            thay = True
            if info["ok"]:
                return
        elif thay or info["ok"]:
            raise NapLoi("Bản mới bị lỗi khi khởi động nên ESP32 đã tự quay về bản cũ. Xem lại code vừa sửa.")
    if ip == "192.168.4.1":
        raise NapLoi("Đã gửi xong nhưng chưa kiểm tra lại được. Máy tính có thể đã rớt WiFi PID-Motor, vào lại rồi mở 192.168.4.1.")
    raise NapLoi("Đã gửi xong nhưng không thấy ESP32 trở lại mạng. Mở web kiểm tra, hoặc nạp lại bằng cáp USB.")


# ------------------------- PlatformIO -------------------------
def pio(*args):
    return subprocess.call([sys.executable, "-m", "platformio", "run", "-d", ROOT] + list(args))


def main():
    kieu = sys.argv[1].lower() if len(sys.argv) > 1 else "auto"
    if kieu not in ("auto", "wifi", "usb"):
        raise NapLoi("Chỉ nhận: wifi hoặc usb (để trống = tự chọn).")
    pw = mat_khau()

    print("\n[1/2] Build code...", flush=True)
    if pio():
        raise NapLoi("Code bị lỗi khi build, xem dòng chữ đỏ (error) ở trên. ESP32 chưa bị thay đổi gì.")

    print("\n[2/2] Nạp vào ESP32...", flush=True)
    if kieu != "usb":
        ip, _ = tim_esp()
        if ip:
            nap_wifi(ip, pw)
            print("\n=== XONG. ESP32 đang chạy code mới. Mở web: http://%s ===" % ip)
            return
        if kieu == "wifi":
            raise NapLoi("Không thấy ESP32 trên WiFi. Máy tính phải cùng mạng với ESP32, hoặc vào WiFi PID-Motor.")
        print("  Chuyển sang nạp bằng cáp USB.", flush=True)
    if pio("-t", "upload"):
        raise NapLoi("Nạp qua USB không được. Kiểm tra: đã cắm cáp chưa, đã tắt Serial Monitor và trang điều khiển USB chưa, "
                     "thử rút dây DATA của DHT22 (chân D2) hoặc giữ nút BOOT lúc nạp.")
    print("\n=== XONG. Đã nạp bằng cáp USB. Lần sau ESP32 ở cùng mạng WiFi là nạp không cần cáp. ===")


if __name__ == "__main__":
    try:
        main()
    except NapLoi as e:
        print("\n*** CHƯA ĐƯỢC: %s" % e)
        sys.exit(1)
    except KeyboardInterrupt:
        print("\nĐã dừng.")
        sys.exit(1)
