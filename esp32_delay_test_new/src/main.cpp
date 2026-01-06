#include <Arduino.h>

// GPIO 腳位定義（與 esp32_trigger_box 相同）
#define GPIO_OUT 5   // 輸出腳位
#define GPIO_IN  4   // 輸入腳位（與 GPIO5 相接）

// 測試參數
#define TEST_COUNT 100  // 每次測試的次數
#define TIMEOUT_US 10000 // 超時 10ms

bool currentState = false;

// 測量單次延遲 (微秒)
long measureDelay(bool toHigh) {
  unsigned long startTime = micros();

  if (toHigh) {
    digitalWrite(GPIO_OUT, HIGH);
    while (digitalRead(GPIO_IN) == LOW) {
      if (micros() - startTime > TIMEOUT_US) {
        return -1;  // 超時
      }
    }
  } else {
    digitalWrite(GPIO_OUT, LOW);
    while (digitalRead(GPIO_IN) == HIGH) {
      if (micros() - startTime > TIMEOUT_US) {
        return -1;  // 超時
      }
    }
  }

  return micros() - startTime;
}

// 執行多次測試並統計
void runTest(bool toHigh) {
  long delays[TEST_COUNT];
  long minDelay = LONG_MAX;
  long maxDelay = 0;
  long totalDelay = 0;
  int validCount = 0;

  // 先設定初始狀態
  digitalWrite(GPIO_OUT, toHigh ? LOW : HIGH);
  delayMicroseconds(100);

  for (int i = 0; i < TEST_COUNT; i++) {
    long d = measureDelay(toHigh);

    if (d >= 0) {
      delays[validCount] = d;
      totalDelay += d;
      if (d < minDelay) minDelay = d;
      if (d > maxDelay) maxDelay = d;
      validCount++;
    }

    // 恢復初始狀態
    digitalWrite(GPIO_OUT, toHigh ? LOW : HIGH);
    delayMicroseconds(100);
  }

  if (validCount > 0) {
    Serial.print(toHigh ? "HIGH" : "LOW ");
    Serial.print(" | 次數: ");
    Serial.print(validCount);
    Serial.print(" | 最小: ");
    Serial.print(minDelay);
    Serial.print("us | 最大: ");
    Serial.print(maxDelay);
    Serial.print("us | 平均: ");
    Serial.print(totalDelay / validCount);
    Serial.println("us");
  } else {
    Serial.println("所有測試都超時！請檢查接線。");
  }
}

void setup() {
  // ESP32-S3 USB CDC 需要較長的等待時間
  Serial.begin(115200);
  delay(1000);  // 等待 USB CDC 穩定

  // 等待 Serial 連接（最多 5 秒）
  unsigned long start = millis();
  while (!Serial && millis() - start < 5000) {
    delay(100);
  }
  delay(500);

  Serial.println("\n=================================");
  Serial.println("ESP32 GPIO 延遲測試");
  Serial.println("GPIO5 (輸出) <-> GPIO4 (輸入)");
  Serial.println("=================================");

  // 設定腳位
  pinMode(GPIO_OUT, OUTPUT);
  pinMode(GPIO_IN, INPUT);
  digitalWrite(GPIO_OUT, LOW);
  currentState = false;

  Serial.println("\n指令說明:");
  Serial.println("  H - 單次 LOW->HIGH 測試");
  Serial.println("  L - 單次 HIGH->LOW 測試");
  Serial.println("  T - 執行完整測試 (100次)");
  Serial.println("  ? - 查詢當前狀態");
  Serial.println("  R - 讀取 GPIO4 輸入值");
  Serial.println("=================================\n");
  Serial.println("READY");
}

void loop() {
  if (Serial.available()) {
    char cmd = Serial.read();

    switch (cmd) {
      case 'H':
      case 'h':
        {
          // 先確保是 LOW
          digitalWrite(GPIO_OUT, LOW);
          delayMicroseconds(100);

          long d = measureDelay(true);
          currentState = true;

          if (d >= 0) {
            Serial.print("LOW->HIGH 延遲: ");
            Serial.print(d);
            Serial.println(" us");
          } else {
            Serial.println("超時！");
          }
        }
        break;

      case 'L':
      case 'l':
        {
          // 先確保是 HIGH
          digitalWrite(GPIO_OUT, HIGH);
          delayMicroseconds(100);

          long d = measureDelay(false);
          currentState = false;

          if (d >= 0) {
            Serial.print("HIGH->LOW 延遲: ");
            Serial.print(d);
            Serial.println(" us");
          } else {
            Serial.println("超時！");
          }
        }
        break;

      case 'T':
      case 't':
        Serial.println("\n執行延遲測試 (各100次)...\n");
        runTest(true);   // LOW -> HIGH
        runTest(false);  // HIGH -> LOW
        Serial.println();
        break;

      case '?':
        Serial.print("GPIO5=");
        Serial.print(currentState ? "HIGH" : "LOW");
        Serial.print(", GPIO4=");
        Serial.println(digitalRead(GPIO_IN) ? "HIGH" : "LOW");
        break;

      case 'R':
      case 'r':
        Serial.print("GPIO4 輸入: ");
        Serial.println(digitalRead(GPIO_IN) ? "HIGH" : "LOW");
        break;

      case '\n':
      case '\r':
        break;

      default:
        Serial.print("未知指令: ");
        Serial.println(cmd);
        break;
    }
  }
}
