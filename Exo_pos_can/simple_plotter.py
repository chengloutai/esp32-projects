#!/usr/bin/env python3
"""
簡化版 CAN 數據即時繪圖工具
確保圖表正確顯示
"""

import serial
import matplotlib.pyplot as plt
import matplotlib.animation as animation
from collections import deque
import numpy as np
import time
from datetime import datetime

# 設定 matplotlib 互動模式
plt.ion()

class SimpleCANPlotter:
    def __init__(self, port='/dev/cu.usbserial-110', baud=115200):
        self.port = port
        self.baud = baud
        
        # 數據存儲（最多顯示 50 個點）
        self.max_points = 50
        self.timestamps = deque(maxlen=self.max_points)
        self.temperatures = deque(maxlen=self.max_points)
        self.currents = deque(maxlen=self.max_points)
        self.speeds = deque(maxlen=self.max_points)
        self.encoders = deque(maxlen=self.max_points)
        self.accelerations = deque(maxlen=self.max_points)
        
        # 統計
        self.start_time = None
        self.data_count = 0
        
        # 連接序列埠
        self.connect_serial()
        
        # 設置圖表
        self.setup_plots()
        
    def connect_serial(self):
        """連接序列埠"""
        try:
            self.ser = serial.Serial(self.port, self.baud, timeout=1)
            print(f"✅ 連接成功: {self.port}")
            time.sleep(2)
        except Exception as e:
            print(f"❌ 序列埠連接失敗: {e}")
            exit(1)
            
    def setup_plots(self):
        """設置圖表"""
        # 創建 2x3 子圖
        self.fig, self.axes = plt.subplots(2, 3, figsize=(12, 8))
        self.fig.suptitle('ESP32 CAN 馬達即時監控', fontsize=14)
        
        # 設置子圖標題
        titles = ['溫度 (°C)', '電流 (原始值)', '速度 (dps)', 
                 '編碼器位置', '加速度 (dps/s)', '數據有效性']
        
        for i, ax in enumerate(self.axes.flat):
            ax.set_title(titles[i])
            ax.grid(True, alpha=0.3)
            ax.set_xlabel('時間 (秒)')
            
        plt.tight_layout()
        plt.show()
        
    def parse_data(self, line):
        """解析 CSV 數據"""
        try:
            parts = line.strip().split(',')
            if len(parts) != 8:
                return None
                
            return {
                'timestamp': int(parts[0]),
                'temperature': int(parts[1]),
                'current': int(parts[2]),
                'speed': int(parts[3]),
                'encoder': int(parts[4]),
                'acceleration': int(parts[5]),
                'status_valid': int(parts[6]),
                'accel_valid': int(parts[7])
            }
        except:
            return None
            
    def update_data(self, data):
        """更新數據"""
        if self.start_time is None:
            self.start_time = data['timestamp']
            
        # 轉換為相對時間
        rel_time = (data['timestamp'] - self.start_time) / 1000.0
        
        # 添加數據
        self.timestamps.append(rel_time)
        self.temperatures.append(data['temperature'])
        self.currents.append(data['current'])
        self.speeds.append(data['speed'])
        self.encoders.append(data['encoder'])
        self.accelerations.append(data['acceleration'])
        
        self.data_count += 1
        
    def update_plots(self):
        """更新圖表"""
        if len(self.timestamps) < 2:
            return
            
        times = list(self.timestamps)
        
        # 清除所有子圖
        for ax in self.axes.flat:
            ax.clear()
            ax.grid(True, alpha=0.3)
            ax.set_xlabel('時間 (秒)')
            
        # 重新設置標題和繪製數據
        self.axes[0,0].set_title('溫度 (°C)')
        self.axes[0,0].plot(times, list(self.temperatures), 'r-', linewidth=2)
        
        self.axes[0,1].set_title('電流 (原始值)')
        self.axes[0,1].plot(times, list(self.currents), 'g-', linewidth=2)
        
        self.axes[0,2].set_title('速度 (dps)')
        self.axes[0,2].plot(times, list(self.speeds), 'b-', linewidth=2)
        
        self.axes[1,0].set_title('編碼器位置')
        self.axes[1,0].plot(times, list(self.encoders), 'c-', linewidth=2)
        
        self.axes[1,1].set_title('加速度 (dps/s)')
        self.axes[1,1].plot(times, list(self.accelerations), 'm-', linewidth=2)
        
        self.axes[1,2].set_title(f'數據計數: {self.data_count}')
        self.axes[1,2].text(0.5, 0.5, f'已收集\n{self.data_count} 筆數據', 
                           ha='center', va='center', fontsize=16)
        
        # 更新顯示
        plt.draw()
        plt.pause(0.01)
        
    def run(self):
        """主要運行循環"""
        print("🔍 等待 ESP32 數據...")
        print("📊 圖表視窗應該已經開啟")
        print("🛑 按 Ctrl+C 停止")
        
        try:
            while True:
                if self.ser.in_waiting > 0:
                    line = self.ser.readline().decode('utf-8', errors='ignore').strip()
                    
                    # 跳過非數據行
                    if not line or 'DATA_START' in line or not line[0].isdigit():
                        continue
                        
                    # 解析數據
                    data = self.parse_data(line)
                    if data:
                        self.update_data(data)
                        
                        # 每收集 5 筆數據更新一次圖表
                        if self.data_count % 5 == 0:
                            self.update_plots()
                            print(f"📊 已更新圖表 - 數據計數: {self.data_count}")
                            
                time.sleep(0.01)
                
        except KeyboardInterrupt:
            print("🛑 停止數據收集")
        finally:
            self.ser.close()
            plt.ioff()
            plt.show()  # 保持圖表顯示

if __name__ == '__main__':
    plotter = SimpleCANPlotter()
    plotter.run()