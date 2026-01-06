import serial
import time
import json
import sys

PORT = "/dev/cu.usbmodem1101"   # 修改成你的實際序列埠
BAUD = 115200

def open_serial(port, baud, timeout=1.0):
    try:
        ser = serial.Serial(port, baud, timeout=timeout)
        time.sleep(2)  # 等 ESP32 重啟
        return ser
    except serial.SerialException as e:
        print(f"[ERR] 無法開啟序列埠 {port}: {e}")
        sys.exit(1)

def send_json(ser, payload):
    msg = json.dumps(payload, separators=(",", ":")) + "\n"
    ser.write(msg.encode("utf-8"))
    ser.flush()
    print("Sent:", msg.strip())

def main():
    ser = open_serial(PORT, BAUD)
    try:
        payload = {"motor": 1, "control": "open", "angle": 90}

        for i in range(10):   # 發送 10 次
            send_json(ser, payload)
            time.sleep(0.5)   # 每次間隔 0.5 秒，可自行調整

        # 如果要再「關閉」馬達，可在這裡補一行：
        # send_json(ser, {"motor": 1, "control": "close"})

    finally:
        ser.close()

if __name__ == "__main__":
    main()
