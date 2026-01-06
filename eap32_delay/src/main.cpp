#include <Arduino.h>
#include <SPI.h>

// GPIO 輸出腳位（連接到 ADS1256 AIN0）
#define GPIO_OUT 6

// ADS1256 腳位定義（與 esp32_adc_ads1256 相同）
#define ADS1256_SCLK  9
#define ADS1256_MOSI  10
#define ADS1256_MISO  11
#define ADS1256_DRDY  12
#define ADS1256_CS    13
#define ADS1256_RST   14

// ADS1256 暫存器
#define ADS1256_REG_STATUS 0x00
#define ADS1256_REG_MUX    0x01
#define ADS1256_REG_ADCON  0x02
#define ADS1256_REG_DRATE  0x03

// ADS1256 指令
#define ADS1256_CMD_WAKEUP   0x00
#define ADS1256_CMD_RDATA    0x01
#define ADS1256_CMD_RREG     0x10
#define ADS1256_CMD_WREG     0x50
#define ADS1256_CMD_SELFCAL  0xF0
#define ADS1256_CMD_SYNC     0xFC
#define ADS1256_CMD_RESET    0xFE

// ADS1256 數據速率
#define ADS1256_DRATE_7500   0xD0  // 7500 SPS

// 電壓閾值（24-bit ADC，Vref=2.5V）
// HIGH 閾值：約 2.5V (3.3V 輸出經分壓或直接輸入)
// LOW 閾值：約 0.5V
#define HIGH_THRESHOLD  4000000L  // 約 1.2V 以上
#define LOW_THRESHOLD   1000000L  // 約 0.3V 以下
#define TIMEOUT_US      100000    // 100ms 超時

SPIClass *spi = NULL;
bool currentState = false;  // 當前 GPIO 狀態

// 等待 DRDY
void waitDRDY() {
  unsigned long timeout = millis();
  while (digitalRead(ADS1256_DRDY) == HIGH) {
    if (millis() - timeout > 1000) {
      return;
    }
  }
}

// 寫入暫存器
void writeRegister(uint8_t reg, uint8_t value) {
  waitDRDY();
  spi->beginTransaction(SPISettings(1920000, MSBFIRST, SPI_MODE1));
  digitalWrite(ADS1256_CS, LOW);
  delayMicroseconds(5);
  spi->transfer(ADS1256_CMD_WREG | reg);
  spi->transfer(0x00);
  spi->transfer(value);
  digitalWrite(ADS1256_CS, HIGH);
  spi->endTransaction();
  delay(2);
}

// 讀取暫存器
uint8_t readRegister(uint8_t reg) {
  waitDRDY();
  spi->beginTransaction(SPISettings(1920000, MSBFIRST, SPI_MODE1));
  digitalWrite(ADS1256_CS, LOW);
  delayMicroseconds(5);
  spi->transfer(ADS1256_CMD_RREG | reg);
  spi->transfer(0x00);
  delayMicroseconds(5);
  uint8_t value = spi->transfer(0xFF);
  digitalWrite(ADS1256_CS, HIGH);
  spi->endTransaction();
  return value;
}

// 快速讀取 ADC（不等待 DRDY，用於連續讀取）
long readADCFast() {
  // 等待 DRDY
  while (digitalRead(ADS1256_DRDY) == HIGH);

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

// 等待電壓變化並回報
void waitForVoltageChange(bool expectHigh) {
  unsigned long startTime = micros();
  long threshold = expectHigh ? HIGH_THRESHOLD : LOW_THRESHOLD;

  spi->beginTransaction(SPISettings(2500000, MSBFIRST, SPI_MODE1));

  while (true) {
    // 讀取 ADC
    long adcValue = readADCFast();

    // 檢查是否達到閾值
    bool detected = expectHigh ? (adcValue > threshold) : (adcValue < threshold);

    if (detected) {
      unsigned long elapsed = micros() - startTime;
      spi->endTransaction();

      // 回傳格式: ADC值,內部延遲(μs)
      Serial.print(adcValue);
      Serial.print(",");
      Serial.println(elapsed);
      return;
    }

    // 超時保護
    if (micros() - startTime > TIMEOUT_US) {
      spi->endTransaction();
      Serial.print("TIMEOUT,");
      Serial.println(adcValue);
      return;
    }
  }
}

// 初始化 ADS1256
bool initADS1256() {
  // 設定控制腳位
  pinMode(ADS1256_CS, OUTPUT);
  pinMode(ADS1256_DRDY, INPUT);
  pinMode(ADS1256_RST, OUTPUT);

  digitalWrite(ADS1256_CS, HIGH);
  digitalWrite(ADS1256_RST, HIGH);
  delay(200);

  // 硬體重置
  digitalWrite(ADS1256_RST, LOW);
  delay(1);
  digitalWrite(ADS1256_RST, HIGH);
  delay(500);

  // 初始化 SPI
  spi = new SPIClass(HSPI);
  spi->begin(ADS1256_SCLK, ADS1256_MISO, ADS1256_MOSI, ADS1256_CS);
  spi->setFrequency(1920000);
  spi->setDataMode(SPI_MODE1);
  spi->setBitOrder(MSBFIRST);
  delay(100);

  // 測試 SPI 通訊
  uint8_t status = readRegister(ADS1256_REG_STATUS);
  if (status == 0xFF || status == 0x00) {
    return false;
  }

  // 發送重置命令
  spi->beginTransaction(SPISettings(1920000, MSBFIRST, SPI_MODE1));
  digitalWrite(ADS1256_CS, LOW);
  spi->transfer(ADS1256_CMD_RESET);
  digitalWrite(ADS1256_CS, HIGH);
  spi->endTransaction();
  delay(10);

  // 設定暫存器
  writeRegister(ADS1256_REG_STATUS, 0x07);  // Buffer 啟用
  writeRegister(ADS1256_REG_ADCON, 0x00);   // 增益=1
  writeRegister(ADS1256_REG_DRATE, ADS1256_DRATE_7500);  // 7500 SPS
  writeRegister(ADS1256_REG_MUX, 0x08);     // AIN0 vs AINCOM

  // 自我校準
  spi->beginTransaction(SPISettings(1920000, MSBFIRST, SPI_MODE1));
  digitalWrite(ADS1256_CS, LOW);
  spi->transfer(ADS1256_CMD_SELFCAL);
  digitalWrite(ADS1256_CS, HIGH);
  spi->endTransaction();
  delay(400);

  return true;
}

void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000) {
    delay(10);
  }
  delay(500);

  Serial.println("\n=================================");
  Serial.println("ESP32 + ADS1256 延遲檢測系統");
  Serial.println("=================================");

  // 設定 GPIO 輸出
  pinMode(GPIO_OUT, OUTPUT);
  digitalWrite(GPIO_OUT, LOW);
  currentState = false;
  Serial.print("GPIO");
  Serial.print(GPIO_OUT);
  Serial.println(" 設為輸出，初始 LOW");

  // 初始化 ADS1256
  Serial.println("初始化 ADS1256...");
  if (!initADS1256()) {
    Serial.println("ADS1256 初始化失敗！請檢查接線。");
    while (1) delay(1000);
  }
  Serial.println("ADS1256 初始化成功 (7500 SPS)");

  Serial.println("\n指令說明:");
  Serial.println("  H - 設定 GPIO6 為 HIGH");
  Serial.println("  L - 設定 GPIO6 為 LOW");
  Serial.println("  ? - 查詢當前狀態");
  Serial.println("  R - 讀取當前 ADC 值");
  Serial.println("\n回應格式: ADC值,內部延遲(μs)");
  Serial.println("=================================\n");
  Serial.println("READY");
}

void loop() {
  if (Serial.available()) {
    char cmd = Serial.read();

    switch (cmd) {
      case 'H':
      case 'h':
        digitalWrite(GPIO_OUT, HIGH);
        currentState = true;
        waitForVoltageChange(true);
        break;

      case 'L':
      case 'l':
        digitalWrite(GPIO_OUT, LOW);
        currentState = false;
        waitForVoltageChange(false);
        break;

      case '?':
        Serial.print("GPIO");
        Serial.print(GPIO_OUT);
        Serial.print("=");
        Serial.println(currentState ? "HIGH" : "LOW");
        break;

      case 'R':
      case 'r':
        {
          spi->beginTransaction(SPISettings(2500000, MSBFIRST, SPI_MODE1));
          long adcValue = readADCFast();
          spi->endTransaction();
          Serial.println(adcValue);
        }
        break;

      case '\n':
      case '\r':
        // 忽略換行符
        break;

      default:
        Serial.print("未知指令: ");
        Serial.println(cmd);
        break;
    }
  }
}
