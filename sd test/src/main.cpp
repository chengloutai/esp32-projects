#include <Arduino.h>  // ⚠️ 一定要加這行，否則 Serial、analogRead() 都會錯！

const int analogPin = 0;  // GPIO0
unsigned long nowMicros;

void setup() {
  Serial.begin(115200);       // 串口輸出速率
  analogReadResolution(12);   // 設定為 12-bit ADC（0~4095）
}

void loop() {
  nowMicros = micros();                           // 現在時間（微秒）
  int raw = analogRead(analogPin);                // 讀取 ADC 值
  float voltage = (raw / 4095.0) * 3.3;            // 換算成電壓

  Serial.print(nowMicros); Serial.print(", ");
  Serial.println(voltage, 5);                     // 輸出到 Serial
}
