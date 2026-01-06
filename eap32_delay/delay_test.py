#!/usr/bin/env python3
"""ESP32 + ADS1256 延遲測試腳本 - 執行 1000 次測試並繪製統計圖"""

import serial
import time
import numpy as np
import matplotlib.pyplot as plt
from collections import defaultdict

# 設定
SERIAL_PORT = '/dev/cu.usbmodem1101'
BAUD_RATE = 115200
TEST_COUNT = 1000

def run_test():
    delays = []
    timeouts = 0

    print(f"連接到 {SERIAL_PORT}...")
    ser = serial.Serial(SERIAL_PORT, BAUD_RATE, timeout=2)
    time.sleep(2)  # 等待 ESP32 重置

    # 清空緩衝區
    ser.reset_input_buffer()

    # 等待 READY
    print("等待 ESP32 就緒...")
    while True:
        line = ser.readline().decode('utf-8', errors='ignore').strip()
        if line:
            print(f"  {line}")
        if 'READY' in line:
            break

    print(f"\n開始測試 {TEST_COUNT} 次...")
    print("-" * 50)

    current_state = False  # 從 LOW 開始

    for i in range(TEST_COUNT):
        # 交替發送 H 和 L
        cmd = 'H' if not current_state else 'L'
        current_state = not current_state

        ser.write(cmd.encode())

        # 讀取回應
        response = ser.readline().decode('utf-8', errors='ignore').strip()

        if response:
            if response.startswith('TIMEOUT'):
                timeouts += 1
                if (i + 1) % 100 == 0:
                    print(f"  [{i+1}/{TEST_COUNT}] TIMEOUT")
            else:
                try:
                    parts = response.split(',')
                    if len(parts) >= 2:
                        adc_value = int(parts[0])
                        delay_us = int(parts[1])
                        delays.append(delay_us)

                        if (i + 1) % 100 == 0:
                            print(f"  [{i+1}/{TEST_COUNT}] ADC={adc_value}, Delay={delay_us}μs")
                except ValueError:
                    print(f"  [{i+1}/{TEST_COUNT}] 解析錯誤: {response}")

        # 短暫延遲避免過快
        time.sleep(0.01)

    ser.close()

    return delays, timeouts

def plot_statistics(delays):
    """繪製統計圖"""
    delays = np.array(delays)

    fig, axes = plt.subplots(2, 2, figsize=(14, 10))
    fig.suptitle('ESP32 + ADS1256 延遲測試統計 (1000次)', fontsize=14, fontweight='bold')

    # 1. 直方圖
    ax1 = axes[0, 0]
    ax1.hist(delays, bins=50, edgecolor='black', alpha=0.7, color='steelblue')
    ax1.axvline(np.mean(delays), color='red', linestyle='--', linewidth=2, label=f'平均值: {np.mean(delays):.1f}μs')
    ax1.axvline(np.median(delays), color='green', linestyle='--', linewidth=2, label=f'中位數: {np.median(delays):.1f}μs')
    ax1.set_xlabel('延遲 (μs)')
    ax1.set_ylabel('次數')
    ax1.set_title('延遲分佈直方圖')
    ax1.legend()
    ax1.grid(True, alpha=0.3)

    # 2. 時序圖
    ax2 = axes[0, 1]
    ax2.plot(delays, alpha=0.7, linewidth=0.5, color='steelblue')
    ax2.axhline(np.mean(delays), color='red', linestyle='--', linewidth=1, label=f'平均值: {np.mean(delays):.1f}μs')
    ax2.set_xlabel('測試次數')
    ax2.set_ylabel('延遲 (μs)')
    ax2.set_title('延遲時序圖')
    ax2.legend()
    ax2.grid(True, alpha=0.3)

    # 3. 箱形圖
    ax3 = axes[1, 0]
    bp = ax3.boxplot(delays, vert=True, patch_artist=True)
    bp['boxes'][0].set_facecolor('steelblue')
    bp['boxes'][0].set_alpha(0.7)
    ax3.set_ylabel('延遲 (μs)')
    ax3.set_title('延遲箱形圖')
    ax3.grid(True, alpha=0.3)

    # 4. 統計資訊
    ax4 = axes[1, 1]
    ax4.axis('off')

    stats_text = f"""
    統計摘要
    ────────────────────────
    測試次數:     {len(delays)}

    平均值:       {np.mean(delays):.2f} μs
    標準差:       {np.std(delays):.2f} μs
    中位數:       {np.median(delays):.2f} μs

    最小值:       {np.min(delays):.2f} μs
    最大值:       {np.max(delays):.2f} μs
    範圍:         {np.max(delays) - np.min(delays):.2f} μs

    百分位數:
      25%:        {np.percentile(delays, 25):.2f} μs
      75%:        {np.percentile(delays, 75):.2f} μs
      95%:        {np.percentile(delays, 95):.2f} μs
      99%:        {np.percentile(delays, 99):.2f} μs
    """

    ax4.text(0.1, 0.5, stats_text, transform=ax4.transAxes, fontsize=12,
             verticalalignment='center', fontfamily='monospace',
             bbox=dict(boxstyle='round', facecolor='wheat', alpha=0.5))

    plt.tight_layout()

    # 儲存圖片
    output_path = '/Users/zhengloutai/Documents/PlatformIO/Projects/eap32_delay/delay_statistics.png'
    plt.savefig(output_path, dpi=150, bbox_inches='tight')
    print(f"\n統計圖已儲存至: {output_path}")

    plt.show()

    return output_path

def main():
    print("=" * 50)
    print("ESP32 + ADS1256 延遲測試")
    print("=" * 50)

    delays, timeouts = run_test()

    print("\n" + "=" * 50)
    print("測試完成!")
    print(f"成功: {len(delays)} 次")
    print(f"超時: {timeouts} 次")

    if delays:
        print(f"\n快速統計:")
        print(f"  平均延遲: {np.mean(delays):.2f} μs")
        print(f"  標準差:   {np.std(delays):.2f} μs")
        print(f"  最小值:   {np.min(delays)} μs")
        print(f"  最大值:   {np.max(delays)} μs")

        plot_statistics(delays)
    else:
        print("沒有有效的延遲數據!")

if __name__ == '__main__':
    main()
