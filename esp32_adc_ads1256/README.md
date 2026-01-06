# ESP32-S3 + ADS1256 ADC 讀取專案

本專案實現了使用 ESP32-S3-N16R8 通過 SPI 介面讀取 ADS1256 24-bit ADC 的 8 個通道數據，並通過串口輸出。

## 硬體配置

### 開發板
- **型號**: ESP32-S3-DevKitM-1 (N16R8)
- **Flash**: 16MB
- **PSRAM**: 8MB

### ADC 模組
- **型號**: ADS1256
- **解析度**: 24-bit
- **通道數**: 8 個差分輸入 (AIN0-AIN7)
- **參考電壓**: 2.485V (可調整)
- **配置採樣率**: 15000 SPS
- **實際採樣率**: ~368 Hz (8 通道輪詢模式)

## 腳位連接 ✅ 已驗證

| ADS1256 | ESP32-S3 GPIO | 說明 |
|---------|---------------|------|
| SCLK    | GPIO 9        | SPI 時鐘 |
| DIN     | GPIO 10       | SPI MOSI (主機輸出) |
| DOUT    | GPIO 11       | SPI MISO (主機輸入) |
| DRDY    | GPIO 12       | 數據準備好信號 |
| CS      | GPIO 13       | 片選信號 (閒置時拉高) |
| RST     | GPIO 14       | 硬體重置 |
| VDD     | 3.3V/5V       | 電源 (依模組規格) |
| GND     | GND           | 接地 |
| VREF    | 2.5V          | 參考電壓 |
| AINCOM  | GND           | 類比地 |

**重要**: 確保腳位連接正確，特別是 MISO (GPIO11) 必須連接到 ADS1256 的 DOUT。

## 軟體配置

### PlatformIO 設定

**重要**: 必須在 `platformio.ini` 中加入以下設定，ESP32-S3 才能通過 USB 串口輸出：

```ini
build_flags =
    -DARDUINO_USB_CDC_ON_BOOT=1
```

完整配置：
```ini
[env:esp32-s3-devkitm-1]
platform = espressif32
board = esp32-s3-devkitm-1
framework = arduino
lib_deps =
    adafruit/Adafruit NeoPixel
monitor_speed = 115200
build_flags =
    -DARDUINO_USB_CDC_ON_BOOT=1
```

### SPI 配置

- **介面**: HSPI
- **頻率**: 1.92 MHz (經 CuriousScientist/ADS1256 驗證)
- **模式**: SPI_MODE1 (CPOL=0, CPHA=1)
- **位元順序**: MSBFIRST

### ADS1256 暫存器設定

- **STATUS**: 0x07 (設定後為 0x36)
- **ADCON**: 0x00 (增益 = 1, PGA 關閉)
- **DRATE**: 0xE0 (15000 SPS)
- **MUX**: 動態切換 (0x08, 0x18, 0x28... 對應 AIN0-7 vs AINCOM)

## 編譯與上傳

```bash
# 編譯
platformio run

# 上傳 (macOS)
platformio run --target upload --upload-port /dev/cu.usbmodem101

# 監視串口
platformio device monitor --baud 115200
```

## 輸出格式

### 初始化診斷信息
```
=========================
ADS1256 初始化中...
=========================
腳位配置:
  SCLK  -> GPIO9
  MOSI  -> GPIO10
  MISO  -> GPIO11
  DRDY  -> GPIO12
  CS    -> GPIO13
  RST   -> GPIO14
執行硬體重置...
初始化 SPI...
SPI 配置: 1.92MHz, MODE1, MSBFIRST

=== 測試 SPI 腳位 ===
執行原始 SPI 傳輸測試...
MISO 回應: cmd1=0x10, cmd2=0x0, data=0x30
✓ MISO 有回應

檢查 DRDY 腳位...
DRDY 當前狀態: LOW
✓ DRDY 為 LOW (數據準備好)

測試 SPI 通訊...
STATUS 暫存器: 0x30
✓ SPI 通訊正常

... (暫存器初始化)

ADS1256 初始化完成！
```

### 數據輸出 (每 100ms 更新)
```
3206622,3203987,401740,208907,305971,192600,162769,162902
3142388,3136245,413365,224354,310076,191282,161107,162623
... | 平均循環: 2.72ms, 實際: 367.9Hz
```

**格式**: `CH0,CH1,CH2,CH3,CH4,CH5,CH6,CH7 (原始 ADC 值)`
- 每行代表一次 8 通道掃描
- 每 10 行顯示一次性能統計

## 調試過程記錄

### 問題 1: 串口無輸出 ✅ 已解決

**現象**: 編譯上傳後無任何輸出

**解決**: 在 `platformio.ini` 加入 `ARDUINO_USB_CDC_ON_BOOT=1`

### 問題 2: 程式卡在 DRDY 等待 ✅ 已解決

**現象**: 程式在初始化時無限等待

**原因**: ADS1256 未供電時 DRDY 一直為 HIGH

**解決**: 加入超時保護機制

```cpp
// loop 中 100ms 超時
unsigned long drdy_timeout = millis();
while (digitalRead(ADS1256_DRDY)) {
    if (millis() - drdy_timeout > 100) {
        break;  // 超時跳出
    }
}
```

### 問題 3: SPI 通訊失敗 (MISO 讀取 0x00 或 0xFF) ✅ 已解決

**現象**:
- 第一塊 ADS1256: MISO 讀取全為 0x00
- 更換腳位前: MISO 讀取全為 0xFF

**根本原因**: 腳位連接錯誤

**解決方案**:
1. 使用診斷函數 `testSPIPins()` 測試原始 SPI 通訊
2. 確認正確的腳位配置:
   - SCLK → GPIO9
   - MOSI → GPIO10
   - MISO → GPIO11 (**關鍵**: 必須連接到 ADS1256 DOUT)
   - DRDY → GPIO12
   - CS → GPIO13
   - RST → GPIO14

**診斷方法**:
```cpp
void testSPIPins() {
  // 不依賴 DRDY 的原始 SPI 測試
  spi->beginTransaction(SPISettings(1920000, MSBFIRST, SPI_MODE1));
  digitalWrite(ADS1256_CS, LOW);
  delayMicroseconds(10);

  uint8_t cmd1 = spi->transfer(0x10);  // RREG STATUS
  uint8_t cmd2 = spi->transfer(0x00);
  delayMicroseconds(10);
  uint8_t data = spi->transfer(0xFF);  // 讀取回應

  digitalWrite(ADS1256_CS, HIGH);
  spi->endTransaction();

  // 檢查 MISO 是否有回應
  if (data == 0xFF) {
    // MISO 未連接或浮空
  } else if (data == 0x00) {
    // MISO 短路到 GND
  } else {
    // ✓ 正常
  }
}
```

## 電壓計算公式

```cpp
// 24-bit 有符號轉換
if (adc_val > 0x7FFFFF) {
    signed_val = -((long)(16777216UL - adc_val));
} else {
    signed_val = (long)adc_val;
}

// 電壓計算
voltage = (signed_val / 8388607.0) * Vref;  // Vref = 2.485V
```

**範圍**: -2.485V 到 +2.485V

**解析度**: 2.485V / 8388607 ≈ 0.296 µV/LSB

## 測試配置

- **信號類型**: 正弦波
- **振幅**: 100 mV
- **頻率**: 1 Hz
- **輸入通道**: AIN0 (CH0)
- **預期 ADC 範圍**: ±337545 (對應 ±100mV)

## 性能指標

### 當前性能 (8 通道輪詢模式)
- **實際採樣率**: 367.9 Hz
- **平均循環時間**: 2.72 ms/循環
- **每循環讀取**: 8 個通道
- **有效單通道採樣率**: 367.9 × 8 ≈ 2943 次/秒

### 性能瓶頸分析
1. **DRDY 等待**: 每個通道切換需等待 DRDY
2. **通道切換**: MUX 寫入 + SYNC + WAKEUP 序列
3. **串口輸出**: 每 100ms 輸出 CSV 數據

### 優化方向
1. **單通道模式**: 可達更高採樣率 (待測試)
2. **連續讀取模式 (RDATAC)**: 減少命令開銷
3. **使用中斷處理 DRDY**: 減少輪詢延遲
4. **減少串口輸出**: 或使用二進位格式

## 未來改進計劃

- [ ] **測試 1**: Serial 通訊效率測試
  - 不同輸出格式 (CSV, 二進位, 緊湊格式)
  - 不同 baud rate (115200, 921600, 2000000)

- [ ] **測試 2**: SPI 通訊效率測試
  - 分析各階段耗時 (DRDY wait, MUX write, RDATA)
  - 測試不同 SPI 頻率

- [ ] **測試 3**: 單通道最大採樣率
  - 固定 AIN0
  - 測試 RDATAC 連續讀取模式
  - 不同 DRATE 設定

- [ ] 啟用 PGA 增益 (適合 µV 級信號)
- [ ] 實現 DRDY 中斷處理
- [ ] 增加數據緩衝和批次傳輸

## 參考資料

- [ADS1256 Datasheet](https://www.ti.com/product/ADS1256)
- [ESP32-S3 技術手冊](https://www.espressif.com/en/products/socs/esp32-s3)
- [CuriousScientist ADS1256 Library](https://github.com/CuriousScientist0/ADS1256) - SPI 配置參考

## 版本記錄

**v1.1** (2025-12-20)
- ✅ 修復 SPI 通訊問題（腳位配置錯誤）
- ✅ 更新 SPI 頻率為 1.92 MHz（經驗證可靠）
- ✅ 新增診斷功能 (`testSPIPins()`, `checkDRDYPin()`, `dumpRegisters()`)
- ✅ 成功讀取 8 通道 ADC 數據
- ✅ 實際採樣率 367.9 Hz (8 通道輪詢)

**v1.0** (2025-12-20)
- 初始版本
- 8 通道讀取
- DRDY 超時保護
- 串口輸出

---

**專案狀態**: ✅ 正常運作

**最後更新**: 2025-12-20