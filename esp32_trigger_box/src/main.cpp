/**
 * ESP32 Trigger Box - GPIO 延遲測試
 *
 * GPIO5 (輸出) <-> GPIO4 (輸入) 短路測試
 * 由 ESP32 內部測量延遲
 */

#include <Arduino.h>
#include "config.h"

#define TEST_COUNT 100
#define TIMEOUT_US 10000

bool currentState = false;

// 測量單次延遲 (微秒)
long measureDelay(bool toHigh) {
  unsigned long startTime = micros();

  if (toHigh) {
    digitalWrite(PIN_SELF_TEST_OUT, HIGH);
    while (digitalRead(PIN_SELF_TEST_IN) == LOW) {
      if (micros() - startTime > TIMEOUT_US) {
        return -1;
      }
    }
  } else {
    digitalWrite(PIN_SELF_TEST_OUT, LOW);
    while (digitalRead(PIN_SELF_TEST_IN) == HIGH) {
      if (micros() - startTime > TIMEOUT_US) {
        return -1;
      }
    }
  }

  return micros() - startTime;
}

// 執行多次測試並統計
void runTest(bool toHigh) {
  long minDelay = LONG_MAX;
  long maxDelay = 0;
  long totalDelay = 0;
  int validCount = 0;

  digitalWrite(PIN_SELF_TEST_OUT, toHigh ? LOW : HIGH);
  delayMicroseconds(100);

  for (int i = 0; i < TEST_COUNT; i++) {
    long d = measureDelay(toHigh);

    if (d >= 0) {
      totalDelay += d;
      if (d < minDelay) minDelay = d;
      if (d > maxDelay) maxDelay = d;
      validCount++;
    }

    digitalWrite(PIN_SELF_TEST_OUT, toHigh ? LOW : HIGH);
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
  Serial.begin(SERIAL_BAUD);
  delay(1000);

  unsigned long start = millis();
  while (!Serial && millis() - start < 5000) {
    delay(100);
  }
  delay(500);

  // 設定腳位
  pinMode(PIN_LED_TRIGGER, OUTPUT);
  pinMode(PIN_TTL_OUTPUT, OUTPUT);
  pinMode(PIN_SELF_TEST_OUT, OUTPUT);
  pinMode(PIN_SELF_TEST_IN, INPUT);

  digitalWrite(PIN_LED_TRIGGER, LOW);
  digitalWrite(PIN_TTL_OUTPUT, LOW);
  digitalWrite(PIN_SELF_TEST_OUT, LOW);
  currentState = false;

  Serial.println("\n=================================");
  Serial.println("ESP32 Trigger Box - GPIO 延遲測試");
  Serial.println("GPIO5 (輸出) <-> GPIO4 (輸入)");
  Serial.println("=================================");

  Serial.println("\n指令說明:");
  Serial.println("  H - 單次 LOW->HIGH 測試");
  Serial.println("  L - 單次 HIGH->LOW 測試");
  Serial.println("  T - 執行完整測試 (100次)");
  Serial.println("  ? - 查詢當前狀態");
  Serial.println("  R - 讀取 GPIO4 輸入值");
  Serial.println("  1 - LED+TTL 觸發 ON");
  Serial.println("  0 - LED+TTL 觸發 OFF");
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
          digitalWrite(PIN_SELF_TEST_OUT, LOW);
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
          digitalWrite(PIN_SELF_TEST_OUT, HIGH);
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
        runTest(true);
        runTest(false);
        Serial.println();
        break;

      case '?':
        Serial.print("GPIO5=");
        Serial.print(currentState ? "HIGH" : "LOW");
        Serial.print(", GPIO4=");
        Serial.println(digitalRead(PIN_SELF_TEST_IN) ? "HIGH" : "LOW");
        break;

      case 'R':
      case 'r':
        Serial.print("GPIO4 輸入: ");
        Serial.println(digitalRead(PIN_SELF_TEST_IN) ? "HIGH" : "LOW");
        break;

      case '1':
        digitalWrite(PIN_LED_TRIGGER, HIGH);
        digitalWrite(PIN_TTL_OUTPUT, HIGH);
        Serial.println("LED+TTL ON");
        break;

      case '0':
        digitalWrite(PIN_LED_TRIGGER, LOW);
        digitalWrite(PIN_TTL_OUTPUT, LOW);
        Serial.println("LED+TTL OFF");
        break;

      case 'i':
        Serial.println("TRIGGER_BOX,v2.0,ESP32S3");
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
