#!/usr/bin/env python3
"""
ADS1256 即時示波器
使用 /Users/zhengloutai/miniconda3/bin/python 執行
"""

import serial
import serial.tools.list_ports
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation
from collections import deque
import numpy as np
import time

# ===== 設定 =====
BAUD_RATE = 921600
VREF = 2.485
ADC_MAX = 8388608.0
WINDOW_SEC = 0.5      # 顯示時間窗口 (0.5秒)
MAX_POINTS = 5000     # 最大點數 (5000 Sa/s * 1秒緩衝)

# ===== 全域變數 =====
times = deque(maxlen=MAX_POINTS)
volts = deque(maxlen=MAX_POINTS)
t0 = 0
count = 0


def find_port():
    """尋找 ESP32 串口"""
    ports = list(serial.tools.list_ports.comports())
    print("串口列表:")
    for i, p in enumerate(ports):
        print(f"  [{i}] {p.device} - {p.description}")

    # 自動選擇
    for p in ports:
        desc = p.description.lower()
        if 'usb' in desc or 'uart' in desc or 'jtag' in desc:
            print(f"自動選擇: {p.device}")
            return p.device

    # 手動選擇
    if ports:
        idx = int(input(f"請選擇 (0-{len(ports)-1}): "))
        return ports[idx].device
    return None


def read_serial(ser):
    """讀取並解析串口數據"""
    global count
    n = 0
    # 使用短超時的 readline，而不是依賴 in_waiting
    # 因為某些系統 in_waiting 不可靠
    max_reads = 300
    while n < max_reads:
        try:
            raw = ser.readline()
            if not raw:  # 超時，沒有更多資料
                break

            line = raw.decode('utf-8', errors='ignore').strip()

            # 調試：顯示收到的資料
            if count < 10:  # 只顯示前幾筆
                print(f"[DEBUG] 收到: '{line}'")

            # 跳過統計行
            if line.startswith('#'):
                continue

            # 跳過空行
            if not line:
                continue

            # 解析 timestamp,adc_value
            if ',' in line:
                parts = line.split(',')
                if len(parts) >= 2:
                    adc = int(parts[1])
                    v = (adc / ADC_MAX) * VREF
                    t = time.time() - t0
                    times.append(t)
                    volts.append(v)
                    count += 1
                    n += 1
                    if count < 10:
                        print(f"[DEBUG] 解析成功: adc={adc}, v={v:.4f}V")
        except Exception as e:
            print(f"[DEBUG] 解析錯誤: {e}")
            break
    return n


def animate(frame, ser, line, ax, info_text):
    """動畫更新"""
    # 讀取數據
    read_serial(ser)

    if len(times) < 2:
        return line, info_text

    # 轉換為 numpy 陣列
    t_arr = np.array(times)
    v_arr = np.array(volts)

    # 時間窗口
    t_now = t_arr[-1]
    t_min = t_now - WINDOW_SEC

    # 篩選窗口內數據
    mask = t_arr >= t_min
    t_show = t_arr[mask]
    v_show = v_arr[mask]

    if len(t_show) < 2:
        return line, info_text

    # 更新波形
    line.set_data(t_show, v_show)

    # 更新座標軸
    ax.set_xlim(t_min, t_now)

    vmin, vmax = v_show.min(), v_show.max()
    margin = max((vmax - vmin) * 0.15, 0.02)
    ax.set_ylim(vmin - margin, vmax + margin)

    # 計算採樣率
    dt = (t_show[-1] - t_show[0]) / (len(t_show) - 1)
    rate = 1.0 / dt if dt > 0 else 0

    # 更新資訊
    info_text.set_text(f'V={v_show[-1]:.4f}V | Vpp={vmax-vmin:.4f}V | {rate:.0f} Sa/s | {count} pts')

    return line, info_text


def main():
    global t0

    print("=" * 50)
    print("ADS1256 即時示波器")
    print("=" * 50)

    # 連接串口
    port = find_port()
    if not port:
        print("找不到串口!")
        return

    print(f"\n連接 {port} @ {BAUD_RATE}...")
    ser = serial.Serial(port, BAUD_RATE, timeout=0.005)  # 5ms 超時，確保快速返回
    time.sleep(2)
    # 不清除緩衝區，因為某些系統 in_waiting 不可靠
    # ser.reset_input_buffer()

    # 顯示 ESP32 訊息（讀取幾行看看）
    print("\nESP32 訊息:")
    for _ in range(5):
        line = ser.readline()
        if line:
            print(" ", line.decode('utf-8', errors='ignore').strip())

    print("\n啟動示波器...")
    t0 = time.time()

    # 建立圖表
    plt.style.use('dark_background')
    fig, ax = plt.subplots(figsize=(12, 6))
    fig.patch.set_facecolor('#0a0a0a')
    ax.set_facecolor('#001500')

    # 初始化線條
    line, = ax.plot([], [], '#00ff00', lw=1)

    # 設定軸
    ax.set_xlabel('Time (s)', color='#aaa')
    ax.set_ylabel('Voltage (V)', color='#aaa')
    ax.tick_params(colors='#888')
    ax.grid(True, color='#003300', alpha=0.5, linestyle=':')
    ax.set_xlim(0, WINDOW_SEC)  # 0.5 秒窗口
    ax.set_ylim(-0.1, 0.1)

    # 資訊文字
    info_text = ax.text(0.02, 0.95, '', transform=ax.transAxes,
                        color='#00ff00', fontsize=11, fontfamily='monospace',
                        verticalalignment='top',
                        bbox=dict(boxstyle='round', facecolor='#000', edgecolor='#0f0', alpha=0.8))

    # 標題
    ax.set_title('ADS1256 Oscilloscope', color='#00ff00', fontsize=14, fontweight='bold')

    # 動畫
    ani = FuncAnimation(fig, animate, fargs=(ser, line, ax, info_text),
                       interval=30, blit=False, cache_frame_data=False)

    # 關閉時清理
    def on_close(evt):
        ser.close()
        print("串口已關閉")
    fig.canvas.mpl_connect('close_event', on_close)

    plt.tight_layout()
    plt.show()

    ser.close()


if __name__ == "__main__":
    main()
