#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

// ESP32-S3 的 RGB LED 腳位（通常是 GPIO48）
#define LED_PIN 48
#define NUM_PIXELS 1  // 只有一個 RGB LED

// 建立 NeoPixel 物件
Adafruit_NeoPixel pixel(NUM_PIXELS, LED_PIN, NEO_GRB + NEO_KHZ800);

void setup() {
  Serial.begin(115200);
  
  // 初始化 RGB LED
  pixel.begin();
  pixel.setBrightness(50);  // 設定亮度（0-255）
  pixel.show();  // 初始化為關閉狀態
  
  Serial.println("ESP32-S3 RGB LED 變色程式啟動！");
}

void loop() {
  // 紅色
  pixel.setPixelColor(0, pixel.Color(255, 0, 0));
  pixel.show();
  Serial.println("紅色");
  delay(1000);
  
  // 綠色
  pixel.setPixelColor(0, pixel.Color(0, 255, 0));
  pixel.show();
  Serial.println("綠色");
  delay(1000);
  
  // 藍色
  pixel.setPixelColor(0, pixel.Color(0, 0, 255));
  pixel.show();
  Serial.println("藍色");
  delay(1000);
  
  // 黃色
  pixel.setPixelColor(0, pixel.Color(255, 255, 0));
  pixel.show();
  Serial.println("黃色");
  delay(1000);
  
  // 紫色
  pixel.setPixelColor(0, pixel.Color(255, 0, 255));
  pixel.show();
  Serial.println("紫色");
  delay(1000);
  
  // 青色
  pixel.setPixelColor(0, pixel.Color(0, 255, 255));
  pixel.show();
  Serial.println("青色");
  delay(1000);
  
  // 白色
  pixel.setPixelColor(0, pixel.Color(255, 255, 255));
  pixel.show();
  Serial.println("白色");
  delay(1000);
  
  // 關閉
  pixel.setPixelColor(0, pixel.Color(0, 0, 0));
  pixel.show();
  Serial.println("關閉");
  delay(1000);
}
