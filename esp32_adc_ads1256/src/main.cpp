#include <Arduino.h>
#include <SPI.h>

// ADS1256 腳位定義（根據新的接線表）
#define ADS1256_SCLK  9    // SCLK -> GPIO9
#define ADS1256_MOSI  10    // DIN (MOSI) -> GPIO10
#define ADS1256_MISO  11   // DOUT (MISO) -> GPIO11
#define ADS1256_DRDY  12   // DRDY -> GPIO12 (建議用中斷)
#define ADS1256_CS    13   // CS -> GPIO13 
#define ADS1256_RST   14   // RST -> GPIO14 (不接也可)


// ADS1256 暫存器
#define ADS1256_REG_STATUS 0x00
#define ADS1256_REG_MUX    0x01
#define ADS1256_REG_ADCON  0x02
#define ADS1256_REG_DRATE  0x03
#define ADS1256_REG_IO     0x04

// ADS1256 指令
#define ADS1256_CMD_WAKEUP   0x00
#define ADS1256_CMD_RDATA    0x01
#define ADS1256_CMD_RDATAC   0x03
#define ADS1256_CMD_SDATAC   0x0F
#define ADS1256_CMD_RREG     0x10
#define ADS1256_CMD_WREG     0x50
#define ADS1256_CMD_SELFCAL  0xF0
#define ADS1256_CMD_SYNC     0xFC
#define ADS1256_CMD_RESET    0xFE

// ADS1256 數據速率設定
#define ADS1256_DRATE_30000  0xF0  // 30000 SPS
#define ADS1256_DRATE_15000  0xE0  // 15000 SPS
#define ADS1256_DRATE_7500   0xD0  // 7500 SPS
#define ADS1256_DRATE_3750   0xC0  // 3750 SPS
#define ADS1256_DRATE_2000   0xB0  // 2000 SPS
#define ADS1256_DRATE_1000   0xA1  // 1000 SPS
#define ADS1256_DRATE_500    0x92  // 500 SPS
#define ADS1256_DRATE_100    0x82  // 100 SPS
#define ADS1256_DRATE_60     0x72  // 60 SPS
#define ADS1256_DRATE_50     0x63  // 50 SPS
#define ADS1256_DRATE_30     0x53  // 30 SPS
#define ADS1256_DRATE_25     0x43  // 25 SPS
#define ADS1256_DRATE_15     0x33  // 15 SPS
#define ADS1256_DRATE_10     0x23  // 10 SPS
#define ADS1256_DRATE_5      0x13  // 5 SPS
#define ADS1256_DRATE_2_5    0x03  // 2.5 SPS

SPIClass *spi = NULL;

// 全局變數用於統計
unsigned long sample_count = 0;
unsigned long last_stat_time = 0;
unsigned long total_loop_time = 0;
unsigned long loop_start_time = 0;
unsigned long start_time = 0;

// 函數聲明
void waitDRDY();
uint8_t readRegister(uint8_t reg);
void writeRegister(uint8_t reg, uint8_t value);

// 診斷：讀取並顯示所有暫存器
void dumpRegisters() {
  Serial.println("\n=== ADS1256 暫存器內容 ===");

  const char* regNames[] = {"STATUS", "MUX", "ADCON", "DRATE", "IO"};

  for (int i = 0; i < 5; i++) {
    uint8_t value = readRegister(i);
    Serial.print(regNames[i]);
    Serial.print(": 0x");
    Serial.print(value, HEX);
    Serial.print(" (");
    Serial.print(value, BIN);
    Serial.println(")");
  }

  Serial.println("預期值:");
  Serial.println("  STATUS: 0x01 (power-on default) 或 0x07 (設定後)");
  Serial.println("  MUX: 0x01 (default) 或 0x08 (設定後 AIN0-AINCOM)");
  Serial.println("  ADCON: 0x20 (default) 或 0x00 (設定後)");
  Serial.println("  DRATE: 0xF0 (default) 或 0xE0 (設定後 15000SPS)");
  Serial.println("==========================\n");
}

// 診斷：測試 SPI 腳位連接
void testSPIPins() {
  Serial.println("\n=== 測試 SPI 腳位 ===");

  // 測試不使用 DRDY 等待的原始 SPI 通訊
  Serial.println("執行原始 SPI 傳輸測試...");

  spi->beginTransaction(SPISettings(1920000, MSBFIRST, SPI_MODE1));
  digitalWrite(ADS1256_CS, LOW);
  delayMicroseconds(10);

  // 發送 RREG STATUS 命令
  uint8_t cmd1 = spi->transfer(0x10);  // RREG | 0x00 (STATUS)
  uint8_t cmd2 = spi->transfer(0x00);  // 讀取 1 個暫存器
  delayMicroseconds(10);
  uint8_t data = spi->transfer(0xFF);  // 讀取數據

  digitalWrite(ADS1256_CS, HIGH);
  spi->endTransaction();

  Serial.print("MISO 回應: cmd1=0x");
  Serial.print(cmd1, HEX);
  Serial.print(", cmd2=0x");
  Serial.print(cmd2, HEX);
  Serial.print(", data=0x");
  Serial.println(data, HEX);

  if (data == 0xFF) {
    Serial.println("⚠ MISO 可能未連接（讀取全為 1）");
  } else if (data == 0x00) {
    Serial.println("⚠ MISO 可能短路到 GND（讀取全為 0）");
  } else {
    Serial.println("✓ MISO 有回應");
  }
}

// 診斷：測試 SPI 通訊
bool testSPICommunication() {
  Serial.println("\n測試 SPI 通訊...");

  // 讀取 STATUS 暫存器（預設應該是 0x01）
  uint8_t status = readRegister(ADS1256_REG_STATUS);

  Serial.print("STATUS 暫存器: 0x");
  Serial.println(status, HEX);

  // 檢查是否為預期值
  if (status == 0xFF || status == 0x00) {
    Serial.println("❌ SPI 通訊失敗！");
    Serial.println("   可能原因：");
    Serial.println("   - SPI 接線錯誤");
    Serial.println("   - ADS1256 未供電");
    Serial.println("   - CS/MOSI/MISO/SCLK 接線問題");
    return false;
  }

  Serial.println("✓ SPI 通訊正常");
  return true;
}

// 診斷：檢查 DRDY 腳位狀態
void checkDRDYPin() {
  Serial.println("\n檢查 DRDY 腳位...");
  Serial.print("DRDY 當前狀態: ");
  Serial.println(digitalRead(ADS1256_DRDY) ? "HIGH" : "LOW");

  if (digitalRead(ADS1256_DRDY) == HIGH) {
    Serial.println("⚠ DRDY 為 HIGH");
    Serial.println("   可能原因：");
    Serial.println("   - ADS1256 正在轉換中");
    Serial.println("   - ADS1256 未初始化");
    Serial.println("   - DRDY 腳位未連接");
  } else {
    Serial.println("✓ DRDY 為 LOW (數據準備好)");
  }
}

void waitDRDY() {
  unsigned long timeout = millis();
  while (digitalRead(ADS1256_DRDY) == HIGH) {
    if (millis() - timeout > 1000) {
      Serial.println("警告: DRDY 超時");
      return;
    }
  }
}

void writeRegister(uint8_t reg, uint8_t value) {
  waitDRDY();

  spi->beginTransaction(SPISettings(1920000, MSBFIRST, SPI_MODE1));
  digitalWrite(ADS1256_CS, LOW);
  delayMicroseconds(5);

  spi->transfer(ADS1256_CMD_WREG | reg);  // WREG 命令 + 暫存器位址
  spi->transfer(0x00);                     // 寫入 1 個暫存器
  spi->transfer(value);                    // 寫入數據

  digitalWrite(ADS1256_CS, HIGH);
  spi->endTransaction();
  delay(2);  // 給足夠時間讓寫入完成
}

uint8_t readRegister(uint8_t reg) {
  waitDRDY();

  spi->beginTransaction(SPISettings(1920000, MSBFIRST, SPI_MODE1));
  digitalWrite(ADS1256_CS, LOW);
  delayMicroseconds(5);

  spi->transfer(ADS1256_CMD_RREG | reg);  // RREG 命令 + 暫存器位址
  spi->transfer(0x00);                     // 讀取 1 個暫存器
  delayMicroseconds(5);                    // t6 延遲
  uint8_t value = spi->transfer(0xFF);     // 讀取數據

  digitalWrite(ADS1256_CS, HIGH);
  spi->endTransaction();

  return value;
}

void sendCommand(uint8_t cmd) {
  waitDRDY();
  digitalWrite(ADS1256_CS, LOW);
  delayMicroseconds(5);
  
  spi->transfer(cmd);
  
  delayMicroseconds(5);
  digitalWrite(ADS1256_CS, HIGH);
  if (cmd == ADS1256_CMD_SYNC) {
    delayMicroseconds(5);
  }
}

long readADC() {
  waitDRDY();
  
  digitalWrite(ADS1256_CS, LOW);
  delayMicroseconds(5);
  
  spi->transfer(ADS1256_CMD_RDATA);
  delayMicroseconds(7);
  
  uint8_t msb = spi->transfer(0xFF);
  uint8_t mid = spi->transfer(0xFF);
  uint8_t lsb = spi->transfer(0xFF);
  
  digitalWrite(ADS1256_CS, HIGH);
  
  long result = ((long)msb << 16) | ((long)mid << 8) | lsb;
  
  // 轉換為有符號 24 位元
  if (result & 0x800000) {
    result |= 0xFF000000;
  }
  
  return result;
}

void setChannel(uint8_t positive, uint8_t negative) {
  uint8_t mux = (positive << 4) | negative;
  writeRegister(ADS1256_REG_MUX, mux);
  
  sendCommand(ADS1256_CMD_SYNC);
  delayMicroseconds(5);
  sendCommand(ADS1256_CMD_WAKEUP);
  delayMicroseconds(10);
}

void setup() {
  Serial.begin(921600);  // 提高 baud rate 以支援更高採樣率
  while(!Serial && millis() < 3000) {
    delay(10);
  }
  delay(500);
  
  Serial.println("\n=========================");
  Serial.println("ADS1256 初始化中...");
  Serial.println("=========================");

  // 設定控制腳位
  pinMode(ADS1256_CS, OUTPUT);
  pinMode(ADS1256_DRDY, INPUT);
  pinMode(ADS1256_RST, OUTPUT);

  Serial.println("腳位配置:");
  Serial.println("  SCLK  -> GPIO9");
  Serial.println("  MOSI  -> GPIO10");
  Serial.println("  MISO  -> GPIO11");
  Serial.println("  DRDY  -> GPIO12");
  Serial.println("  CS    -> GPIO13");
  Serial.println("  RST   -> GPIO14");
  
  // 初始化控制信號（CS 閒置時拉高）
  digitalWrite(ADS1256_CS, HIGH);
  digitalWrite(ADS1256_RST, HIGH);
  
  delay(200);
  
  // 硬體重置
  Serial.println("執行硬體重置...");
  digitalWrite(ADS1256_RST, LOW);
  delay(1);
  digitalWrite(ADS1256_RST, HIGH);
  delay(500);
  
  // 初始化 SPI (HSPI)
  Serial.println("初始化 SPI...");
  spi = new SPIClass(HSPI);
  spi->begin(ADS1256_SCLK, ADS1256_MISO, ADS1256_MOSI, ADS1256_CS);

  // 使用經過驗證的 SPI 配置（參考 CuriousScientist/ADS1256）
  Serial.println("SPI 配置: 1.92MHz, MODE1, MSBFIRST");
  spi->setFrequency(1920000);  // 1.92 MHz (經過驗證的速度)
  spi->setDataMode(SPI_MODE1);  // CPOL=0, CPHA=1
  spi->setBitOrder(MSBFIRST);

  delay(500);

  // 診斷步驟 1: 測試 SPI 腳位連接（不依賴 DRDY）
  testSPIPins();

  // 診斷步驟 2: 檢查 DRDY 腳位初始狀態
  checkDRDYPin();

  // 診斷步驟 3: 測試 SPI 通訊
  if (!testSPICommunication()) {
    Serial.println("\n❌ 初始化失敗：SPI 通訊異常");
    Serial.println("請檢查硬體連接後重新啟動");
    while(1) {
      delay(1000);
    }
  }

  // 診斷步驟 4: 讀取初始暫存器值
  Serial.println("\n讀取初始暫存器值（power-on defaults）:");
  dumpRegisters();
  
  // 根據範例程式碼進行初始化
  digitalWrite(ADS1256_CS, LOW);
  
  // 等待 DRDY（加入超時）
  Serial.println("等待 DRDY...");
  unsigned long drdy_start = millis();
  while (digitalRead(ADS1256_DRDY)) {
    if (millis() - drdy_start > 2000) {
      Serial.println("警告: DRDY 超時！ADS1256 可能未正確連接或未供電");
      Serial.print("DRDY 狀態: ");
      Serial.println(digitalRead(ADS1256_DRDY));
      break;
    }
    delay(1);
  }
  Serial.println("DRDY 就緒或超時");
  
  digitalWrite(ADS1256_CS, LOW);
  delayMicroseconds(10);
  
  // 使用 writeRegister 函數來設定暫存器（更可靠）
  Serial.println("發送重置命令...");
  spi->beginTransaction(SPISettings(1920000, MSBFIRST, SPI_MODE1));
  digitalWrite(ADS1256_CS, LOW);
  spi->transfer(ADS1256_CMD_RESET);
  digitalWrite(ADS1256_CS, HIGH);
  spi->endTransaction();
  delay(10);

  // 設定狀態暫存器
  Serial.println("設定狀態暫存器...");
  writeRegister(ADS1256_REG_STATUS, 0x07);

  // 設定 ADCON 暫存器 (增益=1)
  Serial.println("設定 ADCON 暫存器...");
  writeRegister(ADS1256_REG_ADCON, 0x00);

  // 設定資料速率 (30000 SPS)...
  Serial.println("設定資料速率 (30000 SPS)...");
  writeRegister(ADS1256_REG_DRATE, ADS1256_DRATE_30000);

  // 自我校準
  Serial.println("執行自我校準...");
  spi->beginTransaction(SPISettings(1920000, MSBFIRST, SPI_MODE1));
  digitalWrite(ADS1256_CS, LOW);
  spi->transfer(ADS1256_CMD_SELFCAL);
  digitalWrite(ADS1256_CS, HIGH);
  spi->endTransaction();
  delay(400);
  
  digitalWrite(ADS1256_CS, HIGH);

  // 診斷步驟 4: 驗證配置是否成功
  Serial.println("\n讀取配置後的暫存器值:");
  dumpRegisters();

  // 診斷步驟 5: 最終 DRDY 檢查
  Serial.println("等待第一次數據準備好...");
  unsigned long wait_start = millis();
  while (digitalRead(ADS1256_DRDY) == HIGH) {
    if (millis() - wait_start > 1000) {
      Serial.println("⚠ DRDY 仍然為 HIGH");
      Serial.println("   ADS1256 可能未正確初始化");
      break;
    }
    delay(1);
  }

  if (digitalRead(ADS1256_DRDY) == LOW) {
    Serial.println("✓ DRDY 已變為 LOW，數據準備好！");
  }

  Serial.println("\n=========================");
  Serial.println("ADS1256 初始化完成！");
  Serial.println("測試信號: 100mV, 1Hz 正弦波 @ AIN0");
  Serial.println("預期 CH0 讀數: ±337545 (±100mV)");
  Serial.println("開始高速讀取 ADC 數值 (30000 SPS)...");
  Serial.println("輸出格式: 時間戳(ms),原始ADC值");
  Serial.println("Vref=2.485V, ADC_MAX=8388607");
  Serial.println("=========================\n");
  
  start_time = millis();  // 記錄開始時間
}

void loop() {
  loop_start_time = micros();

  // 等待 DRDY
  while (digitalRead(ADS1256_DRDY));

  spi->beginTransaction(SPISettings(2500000, MSBFIRST, SPI_MODE1));
  digitalWrite(ADS1256_CS, LOW);

  // 設定 MUX (AIN0 vs AINCOM = 0x08)
  spi->transfer(0x51);  // WREG | MUX
  spi->transfer(0x00);  // 寫入 1 個暫存器
  spi->transfer(0x08);  // AIN0 vs AINCOM

  // SYNC + WAKEUP
  spi->transfer(0xFC);  // SYNC
  delayMicroseconds(4);
  spi->transfer(0x00);  // WAKEUP
  delayMicroseconds(20);

  // RDATA 命令
  spi->transfer(0x01);
  delayMicroseconds(6);

  // 讀取 24-bit 資料
  unsigned long adc_val = spi->transfer(0);
  adc_val <<= 8;
  adc_val |= spi->transfer(0);
  adc_val <<= 8;
  adc_val |= spi->transfer(0);

  digitalWrite(ADS1256_CS, HIGH);
  spi->endTransaction();
  
  // 處理負值（24-bit 有符號轉換）
  long signed_val;
  if (adc_val > 0x7FFFFF) {
    signed_val = -((long)(16777216UL - adc_val));
  } else {
    signed_val = (long)adc_val;
  }
  
  sample_count++;

  // 計算這次循環耗時
  unsigned long loop_time = micros() - loop_start_time;
  total_loop_time += loop_time;

  // 輸出數據：時間戳(ms),原始ADC值
  Serial.print(millis() - start_time);
  Serial.print(",");
  Serial.println(signed_val);

  // 每秒輸出一次統計信息（使用 # 開頭以便電腦端程式識別）
  unsigned long current_time = millis();
  if (current_time - last_stat_time >= 1000) {
    last_stat_time = current_time;
    float avg_time = total_loop_time / (float)sample_count;
    float actual_rate = 1000000.0 / avg_time;  // Hz
    
    Serial.print("# 統計: 平均=");
    Serial.print(avg_time, 2);
    Serial.print("μs, 速率=");
    Serial.print(actual_rate, 0);
    Serial.print(" SPS, 樣本數=");
    Serial.println(sample_count);
  }

  // 無延遲，最大化採樣率
}