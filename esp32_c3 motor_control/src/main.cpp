#include <Arduino.h>
#include <Servo.h>          // Dlloydev/ESP32-ESP32S2-AnalogWrite 版本
#include <ArduinoJson.h>    // v7

// ── 腳位 ─────────────────────────────────────
constexpr int PIN_M1  = 9;   // motor 1
constexpr int PIN_M2  = 10;  // motor 2
constexpr int LED_PIN = 8;   // SuperMini 內建 LED

// ── 單一 Servo 實例（Dlloydev 庫支援多 pin 寫入） ──
Servo myservo;

// ── 工具函式 ────────────────────────────────
static inline bool isValidMotor(int m) { return m==1 || m==2; }
static inline int  motorToPin(int m)   { return (m==1)?PIN_M1:(m==2)?PIN_M2:-1; }
static inline int  clampAngle(int a)   { return constrain(a, 0, 180); }

void blinkOK(uint16_t ms=60){
  digitalWrite(LED_PIN, HIGH);
  delay(ms);
  digitalWrite(LED_PIN, LOW);
}

// Dlloydev Servo 寫法：attach(pin) + write(pin, angle)
void attachIfNeeded(int motor){
  int pin = motorToPin(motor);
  if (pin < 0) return;
  // Dlloydev 的 Servo 允許多次 attach 同一腳（內部會處理）
  myservo.attach(pin);
}
void detachIfNeeded(int motor){
  // Dlloydev 的 Servo 需要「針對該 pin」detach；此庫的 API 只有 myservo.detach(pin)
  int pin = motorToPin(motor);
  if (pin < 0) return;
  myservo.detach(pin);
}
void writeAngle(int motor, int angle){
  int pin = motorToPin(motor);
  if (pin < 0) return;
  myservo.write(pin, clampAngle(angle));
}

// ── 純文字指令解析 ───────────────────────────
// 支援：
//  M1=90
//  1:90
//  open 2 45
//  close 1
//  open [1,2] 60
bool handlePlainText(const String& s_in){
  String s = s_in;
  s.trim();
  if (s.length()==0) return false;

  // 1) M1=90 / 1:90
  // ------------------------------------------------
  // 允許空白，先移除空白
  String t = s; t.replace(" ", "");
  int idx_eq = t.indexOf('=');
  int idx_col = t.indexOf(':');
  if (idx_eq>0 || idx_col>0){
    int idx = (idx_eq>0)? idx_eq : idx_col;
    String left  = t.substring(0, idx);
    String right = t.substring(idx+1);
    // left 可能是 "M1" 或 "1"
    left.toUpperCase();
    left.replace("M", "");
    int m = left.toInt();
    int a = right.toInt();
    if (!isValidMotor(m)){ Serial.println(F("{\"ok\":false,\"err\":\"invalid motor\"}")); return true; }
    attachIfNeeded(m);
    writeAngle(m, a);
    Serial.println(F("{\"ok\":true}"));
    blinkOK();
    return true;
  }

  // 2) open/close 語法
  // ------------------------------------------------
  // open 2 45
  // close 1
  // open [1,2] 60
  {
    // 先複製一份、轉小寫
    String cmd = s; cmd.toLowerCase();

    // open/close 兩種指令
    if (cmd.startsWith("open") || cmd.startsWith("close")){
      bool isOpen = cmd.startsWith("open");

      // 取出後面的內容
      String rest = s.substring(isOpen ? 4 : 5); // 保留原大小寫以便解析數字
      rest.trim();

      // 解析 motor 列表
      // 可能是單一數字 "2" 或清單 "[1,2]"
      // 後面可能還接一個角度
      int angle = 90; // 預設角度
      // 嘗試找到最後一個空白，當作 angle
      int lastSpace = rest.lastIndexOf(' ');
      if (isOpen && lastSpace>0){
        // 可能有角度
        String maybeAngle = rest.substring(lastSpace+1);
        maybeAngle.trim();
        if (maybeAngle.length()>0 && isDigit(maybeAngle[0])){
          angle = maybeAngle.toInt();
          rest = rest.substring(0, lastSpace);
          rest.trim();
        }
      }

      // rest 現在應該是 "2" 或 "[1,2]"
      // 解析成 motor list
      Vector<int> motors; // 使用 ArduinoSTL / 或者改用簡單固定陣列
      // 因為預設沒有 Vector，改為手動簡單處理：
      int motorsBuf[8]; int mCount=0;

      if (rest.startsWith("[")){
        // 形如 [1,2,3]
        String inner = rest;
        inner.replace("[", "");
        inner.replace("]", "");
        inner.trim();
        // 以逗點分割
        int start = 0;
        while (start < inner.length()){
          int comma = inner.indexOf(',', start);
          String token = (comma>=0) ? inner.substring(start, comma) : inner.substring(start);
          token.trim();
          if (token.length()){
            int m = token.toInt();
            if (isValidMotor(m) && mCount<8) motorsBuf[mCount++] = m;
          }
          if (comma<0) break;
          start = comma+1;
        }
      } else {
        // 單一 motor
        int m = rest.toInt();
        if (isValidMotor(m)) motorsBuf[mCount++] = m;
      }

      if (mCount==0){
        Serial.println(F("{\"ok\":false,\"err\":\"no valid motor\"}"));
        return true;
      }

      if (isOpen){
        for(int i=0;i<mCount;i++){ attachIfNeeded(motorsBuf[i]); writeAngle(motorsBuf[i], angle); }
      } else {
        for(int i=0;i<mCount;i++){ detachIfNeeded(motorsBuf[i]); }
      }

      Serial.println(F("{\"ok\":true}"));
      blinkOK();
      return true;
    }
  }

  // 沒有吃到任何語法
  return false;
}

// ── JSON 解析（你原本的行為 + v7 改寫） ─────────────────
void handleJson(const String& line) {
  JsonDocument doc;  // v7：動態配置（建議訊息別太大）
  DeserializationError err = deserializeJson(doc, line);
  if (err) {
    Serial.println(err.c_str());
    return;
  }

  blinkOK();

  auto do_one = [&](int motor, const char* ctrl, int angle_given, bool hasAngle) {
    if (!isValidMotor(motor)) return;
    if (strcmp(ctrl, "open") == 0) {
      attachIfNeeded(motor);
      if (hasAngle) writeAngle(motor, angle_given);
    } else if (strcmp(ctrl, "close") == 0) {
      detachIfNeeded(motor);
    }
  };

  const char* control = doc["control"] | "open";
  bool hasAngle = doc.containsKey("angle");
  // 允許 angle 是字串 "90" 或 整數 90
  int angle =  hasAngle ? String(doc["angle"].as<const char*>() ? doc["angle"].as<const char*>() : String(doc["angle"].as<int>())).toInt() : 90;

  if (doc["motor"].is<int>()) {
    do_one(doc["motor"].as<int>(), control, angle, hasAngle);
  } else if (doc["motor"].is<JsonArray>()) {
    for (JsonVariant v : doc["motor"].as<JsonArray>()) {
      do_one(v.as<int>(), control, angle, hasAngle);
    }
  }
  // 可選：回覆一行 OK（方便電腦端讀 ACK）
  Serial.println(F("{\"ok\":true}"));
}

// ── 主程式 ─────────────────────────────────
void setup() {
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  Serial.begin(115200);
  Serial.println(F("Ready. You can send JSON or plain text commands:"));
  Serial.println(F(R"(JSON ex: {"motor":1,"control":"open","angle":90})"));
  Serial.println(F("Text ex:  M1=90  |  1:45  |  open 2 30  |  close 1  |  open [1,2] 60"));
}

void loop() {
  static String line;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\r') continue;

    if (c == '\n') {
      line.trim();
      if (line.length()) {
        // 先嘗試 JSON
        bool parsedAsPlain = false;
        // 快速判斷是不是 JSON
        if (line.startsWith("{") && line.endsWith("}")) {
          handleJson(line);
        } else {
          parsedAsPlain = handlePlainText(line);
          if (!parsedAsPlain) {
            Serial.println(F("{\"ok\":false,\"err\":\"unrecognized command\"}"));
          }
        }
      }
      line = "";
    } else {
      if (line.length() < 360) line += c;
    }
  }
}
