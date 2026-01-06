#include <Arduino.h>

void setup() {
  Serial.begin(115200);      // 啟動序列埠
  delay(500);                // 給序列埠一點時間
  Serial.println("Hello from ESP32-C3!");
}

void loop() {
  Serial.println("Loop is running...");
  delay(1000);               // 每秒列印一次
}
