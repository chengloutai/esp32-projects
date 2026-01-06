#include <Arduino.h>

// EMG 感測器設定
const int EMG_PIN = A0;        // EMG 訊號輸入腳位 (類比腳位)
const int SAMPLE_RATE = 500;   // 取樣頻率 (Hz)

// 變數宣告
int emgValue = 0;              // 原始 EMG 讀取值
float voltage = 0.0;           // 轉換後的電壓值
unsigned long previousMicros = 0;
const unsigned long interval = 1000000 / SAMPLE_RATE; // 取樣間隔 (微秒)

void setup() {
  // 初始化序列通訊
  Serial.begin(115200);
  
  // 設定類比參考電壓為預設值 (5V)
  analogReference(DEFAULT);
  
  // 設定 EMG 輸入腳位
  pinMode(EMG_PIN, INPUT);
  
  Serial.println("EMG 訊號接收系統啟動");
  Serial.println("格式: 時間(ms), 電壓(V)");
}

void loop() {
  unsigned long currentMicros = micros();
  
  // 以固定取樣率讀取 EMG 訊號
  if (currentMicros - previousMicros >= interval) {
    previousMicros = currentMicros;
    
    // 讀取 EMG 類比訊號 (0-1023)
    emgValue = analogRead(EMG_PIN);
    
    // 轉換為電壓值 (0-5V)
    voltage = emgValue * (5.0 / 1023.0);
    
    // 輸出資料: 時間戳記, 電壓值
    Serial.print(millis());
    Serial.print(",");
    Serial.println(voltage, 3);  // 顯示到小數點後3位
  }
}