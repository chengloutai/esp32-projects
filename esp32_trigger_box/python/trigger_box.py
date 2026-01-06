#!/usr/bin/env python3
"""
ESP32 Trigger Box - 延遲測試腳本

功能：
- 測量 GPIO16→GPIO17 短路延遲
- 批量測試並產生統計分析
- 繪製延遲分布圖

配合 ESP32 程式使用：
- H: 單次 LOW->HIGH 測試
- L: 單次 HIGH->LOW 測試
- T: ESP32 內部執行 100 次測試
- R: 讀取 GPIO17 狀態
- ?: 查詢狀態
"""

import serial
import serial.tools.list_ports
import time
import numpy as np
import matplotlib.pyplot as plt
from typing import List, Dict, Tuple, Optional
import re


class TriggerBox:
    def __init__(self, port: str, baud: int = 115200):
        """初始化 Trigger Box 連接"""
        self.ser = serial.Serial(port, baud, timeout=2)
        time.sleep(2)  # 等待 ESP32 啟動
        self.ser.reset_input_buffer()

        # 確認連接
        if self._wait_for_ready():
            print(f"連接成功: {port}")
        else:
            print("警告: 未收到 READY 訊息，但繼續嘗試...")

    def _wait_for_ready(self, timeout: float = 5.0) -> bool:
        """等待 ESP32 就緒"""
        start = time.time()
        while time.time() - start < timeout:
            if self.ser.in_waiting:
                line = self.ser.readline().decode(errors='ignore').strip()
                print(f"  {line}")
                if "READY" in line:
                    return True
        return False

    def _read_line(self, timeout: float = 1.0) -> Optional[str]:
        """讀取一行回應"""
        self.ser.timeout = timeout
        try:
            line = self.ser.readline().decode(errors='ignore').strip()
            return line if line else None
        except Exception:
            return None

    def _flush_input(self):
        """清空輸入緩衝區"""
        self.ser.reset_input_buffer()

    def measure_single(self, to_high: bool = True) -> Optional[int]:
        """
        執行單次延遲測量

        Args:
            to_high: True=LOW->HIGH, False=HIGH->LOW

        Returns:
            延遲時間 (微秒)，失敗返回 None
        """
        self._flush_input()
        cmd = b'H' if to_high else b'L'
        self.ser.write(cmd)

        # 讀取回應，格式: "LOW->HIGH 延遲: XX us" 或 "超時！"
        line = self._read_line(timeout=2.0)
        if line is None:
            return None

        # 解析延遲值
        match = re.search(r'延遲:\s*(\d+)\s*us', line)
        if match:
            return int(match.group(1))

        if "超時" in line:
            print("  測量超時")
            return None

        return None

    def run_esp32_test(self) -> Tuple[Optional[Dict], Optional[Dict]]:
        """
        執行 ESP32 內建的 100 次測試

        Returns:
            (high_stats, low_stats): 兩個方向的統計結果
        """
        self._flush_input()
        self.ser.write(b'T')

        high_stats = None
        low_stats = None

        # 讀取結果 (最多等待 30 秒)
        start = time.time()
        while time.time() - start < 30:
            line = self._read_line(timeout=1.0)
            if line is None:
                continue

            print(f"  {line}")

            # 解析統計行: "HIGH | 次數: 100 | 最小: Xus | 最大: Xus | 平均: Xus"
            if "HIGH" in line and "次數" in line:
                high_stats = self._parse_stats_line(line)
            elif "LOW" in line and "次數" in line:
                low_stats = self._parse_stats_line(line)
                break  # LOW 是最後一行

        return high_stats, low_stats

    def _parse_stats_line(self, line: str) -> Optional[Dict]:
        """解析統計行"""
        try:
            stats = {}
            # 次數
            match = re.search(r'次數:\s*(\d+)', line)
            if match:
                stats['count'] = int(match.group(1))
            # 最小
            match = re.search(r'最小:\s*(\d+)us', line)
            if match:
                stats['min'] = int(match.group(1))
            # 最大
            match = re.search(r'最大:\s*(\d+)us', line)
            if match:
                stats['max'] = int(match.group(1))
            # 平均
            match = re.search(r'平均:\s*(\d+)us', line)
            if match:
                stats['avg'] = int(match.group(1))

            return stats if stats else None
        except Exception:
            return None

    def batch_test(self, count: int = 1000, interval_ms: int = 10) -> Dict[str, List[int]]:
        """
        Python 端批量測試

        Args:
            count: 測試次數
            interval_ms: 測試間隔 (毫秒)

        Returns:
            {'high': [delays], 'low': [delays]}
        """
        results = {'high': [], 'low': []}
        print(f"開始批量測試 ({count} 次)...")

        for i in range(count):
            # 測試 LOW -> HIGH
            delay = self.measure_single(to_high=True)
            if delay is not None:
                results['high'].append(delay)

            time.sleep(interval_ms / 1000)

            # 測試 HIGH -> LOW
            delay = self.measure_single(to_high=False)
            if delay is not None:
                results['low'].append(delay)

            time.sleep(interval_ms / 1000)

            if (i + 1) % 100 == 0:
                print(f"  進度: {i + 1}/{count}")

        print(f"完成! HIGH: {len(results['high'])}, LOW: {len(results['low'])}")
        return results

    def check_status(self) -> str:
        """查詢當前狀態"""
        self._flush_input()
        self.ser.write(b'?')
        line = self._read_line(timeout=1.0)
        return line if line else "無回應"

    def read_input(self) -> str:
        """讀取 GPIO17 狀態"""
        self._flush_input()
        self.ser.write(b'R')
        line = self._read_line(timeout=1.0)
        return line if line else "無回應"

    def close(self):
        """關閉連接"""
        self.ser.close()
        print("連接已關閉")


def print_stats(delays: List[int], label: str = "延遲"):
    """印出統計資訊"""
    if not delays:
        print(f"{label}: 無數據")
        return

    print(f"\n{'='*50}")
    print(f"{label} 統計 (n={len(delays)})")
    print(f"{'='*50}")
    print(f"平均值:   {np.mean(delays):>10.2f} us")
    print(f"標準差:   {np.std(delays):>10.2f} us")
    print(f"最小值:   {np.min(delays):>10.2f} us")
    print(f"最大值:   {np.max(delays):>10.2f} us")
    print(f"P50:      {np.percentile(delays, 50):>10.2f} us")
    print(f"P95:      {np.percentile(delays, 95):>10.2f} us")
    print(f"P99:      {np.percentile(delays, 99):>10.2f} us")
    print(f"{'='*50}")


def plot_distribution(results: Dict[str, List[int]], title: str = "GPIO5 to GPIO4 Latency Distribution"):
    """繪製延遲分布圖"""
    high_delays = results.get('high', [])
    low_delays = results.get('low', [])

    if not high_delays and not low_delays:
        print("No test results")
        return

    fig, axes = plt.subplots(1, 2, figsize=(12, 5))
    plt.subplots_adjust(wspace=0.3)

    # LOW->HIGH Distribution
    if high_delays:
        axes[0].hist(high_delays, bins=50, edgecolor='black', alpha=0.7, color='steelblue')
        axes[0].axvline(np.mean(high_delays), color='r', linestyle='--', linewidth=2,
                        label=f'Mean: {np.mean(high_delays):.1f}us')
        axes[0].set_xlabel('Latency (us)', fontsize=11)
        axes[0].set_ylabel('Count', fontsize=11)
        axes[0].set_title('LOW to HIGH', fontsize=13)
        axes[0].legend(fontsize=10)
        axes[0].grid(True, alpha=0.3)

    # HIGH->LOW Distribution
    if low_delays:
        axes[1].hist(low_delays, bins=50, edgecolor='black', alpha=0.7, color='coral')
        axes[1].axvline(np.mean(low_delays), color='r', linestyle='--', linewidth=2,
                        label=f'Mean: {np.mean(low_delays):.1f}us')
        axes[1].set_xlabel('Latency (us)', fontsize=11)
        axes[1].set_ylabel('Count', fontsize=11)
        axes[1].set_title('HIGH to LOW', fontsize=13)
        axes[1].legend(fontsize=10)
        axes[1].grid(True, alpha=0.3)

    plt.suptitle(title, fontsize=14, fontweight='bold')
    plt.tight_layout()
    plt.savefig('latency_distribution.png', dpi=150, bbox_inches='tight')
    print("Chart saved: latency_distribution.png")
    plt.show()


def export_csv(results: Dict[str, List[int]], filename: str = "latency_data.csv"):
    """匯出原始數據為 CSV"""
    high_delays = results.get('high', [])
    low_delays = results.get('low', [])

    max_len = max(len(high_delays), len(low_delays))
    if max_len == 0:
        print("無測試結果")
        return

    with open(filename, 'w') as f:
        f.write("index,high_us,low_us\n")
        for i in range(max_len):
            high = high_delays[i] if i < len(high_delays) else ""
            low = low_delays[i] if i < len(low_delays) else ""
            f.write(f"{i},{high},{low}\n")

    print(f"數據已儲存: {filename}")


def list_ports():
    """列出可用的串口"""
    ports = serial.tools.list_ports.comports()
    print("可用串口:")
    for port in ports:
        print(f"  {port.device} - {port.description}")
    return ports


def main():
    import sys

    print("="*50)
    print("ESP32 GPIO 延遲測試工具")
    print("="*50)

    # 列出可用串口
    ports = list_ports()

    # 取得 Serial Port
    if len(sys.argv) > 1:
        port = sys.argv[1]
    else:
        print(f"\n使用方式: python trigger_box.py <serial_port>")
        print(f"例如: python trigger_box.py /dev/tty.usbmodem14101")

        # 嘗試自動選擇
        esp_ports = [p for p in ports if 'usb' in p.device.lower() or 'serial' in p.device.lower()]
        if esp_ports:
            port = esp_ports[0].device
            print(f"\n自動選擇: {port}")
        else:
            sys.exit(1)

    # 連接 Trigger Box
    try:
        tb = TriggerBox(port)
    except Exception as e:
        print(f"連接失敗: {e}")
        sys.exit(1)

    try:
        # 檢查狀態
        print(f"\n當前狀態: {tb.check_status()}")
        print(f"GPIO17: {tb.read_input()}")

        # 詢問測試模式
        print("\n選擇測試模式:")
        print("  1. ESP32 內建測試 (快速，100次)")
        print("  2. Python 批量測試 (較慢，可自訂次數)")
        print("  3. 單次測試")
        print("  4. 退出")

        choice = input("\n請選擇 (1-4): ").strip()

        if choice == '1':
            print("\n執行 ESP32 內建測試...")
            high_stats, low_stats = tb.run_esp32_test()

            if high_stats:
                print(f"\nLOW→HIGH: min={high_stats.get('min')}us, max={high_stats.get('max')}us, avg={high_stats.get('avg')}us")
            if low_stats:
                print(f"HIGH→LOW: min={low_stats.get('min')}us, max={low_stats.get('max')}us, avg={low_stats.get('avg')}us")

        elif choice == '2':
            count = int(input("測試次數 (預設 100): ").strip() or "100")
            results = tb.batch_test(count=count, interval_ms=20)

            print_stats(results['high'], "LOW→HIGH")
            print_stats(results['low'], "HIGH→LOW")

            if input("\n繪製圖表? (y/n): ").strip().lower() == 'y':
                plot_distribution(results)

            if input("匯出 CSV? (y/n): ").strip().lower() == 'y':
                export_csv(results)

        elif choice == '3':
            while True:
                cmd = input("\n輸入指令 (H/L/R/?/q): ").strip().upper()
                if cmd == 'Q':
                    break
                elif cmd == 'H':
                    delay = tb.measure_single(to_high=True)
                    print(f"  LOW→HIGH: {delay} us" if delay else "  失敗")
                elif cmd == 'L':
                    delay = tb.measure_single(to_high=False)
                    print(f"  HIGH→LOW: {delay} us" if delay else "  失敗")
                elif cmd == 'R':
                    print(f"  {tb.read_input()}")
                elif cmd == '?':
                    print(f"  {tb.check_status()}")

        elif choice == '4':
            pass

    except KeyboardInterrupt:
        print("\n\n使用者中斷")

    finally:
        tb.close()


if __name__ == "__main__":
    main()
