#include <SPI.h>
#include "mcp_can.h"

constexpr uint8_t  CAN_CS_PIN = 5;
constexpr uint32_t CAN_BAUD   = CAN_1000KBPS;
constexpr uint8_t  ID         = 2;          // 目標電機 ID
constexpr uint32_t TIMEOUT_MS = 200;        // 等回包 200 ms

MCP_CAN CAN(CAN_CS_PIN);

// ────────── 共用工具 ──────────
bool waitReply(unsigned long &rxId, byte &len, uint8_t *buf)
{
  uint32_t t0 = millis();
  while (millis() - t0 < TIMEOUT_MS)
    if (CAN.checkReceive() == CAN_MSGAVAIL)
      return CAN.readMsgBuf(&rxId, &len, buf), true;
  return false;
}

// 讀 0x92 多圈角度
bool readAngle(float &angleDeg)
{
  uint8_t cmd[8] = {0x92};
  CAN.sendMsgBuf(0x140 + ID, 0, 8, cmd);

  unsigned long id; byte len; uint8_t buf[8];
  if (!waitReply(id, len, buf) || id != 0x240 + ID || buf[0] != 0x92)
    return false;

  int32_t raw =  (int32_t)buf[4] |
                ((int32_t)buf[5] << 8) |
                ((int32_t)buf[6] << 16) |
                ((int32_t)buf[7] << 24);
  angleDeg = raw * 0.01f;
  return true;
}

// 讀 0x9A 電機狀態 1
bool readStatus(int8_t &temp, float &voltage, uint16_t &err)
{
  uint8_t cmd[8] = {0x9A};
  CAN.sendMsgBuf(0x140 + ID, 0, 8, cmd);

  unsigned long id; byte len; uint8_t buf[8];
  if (!waitReply(id, len, buf) || id != 0x240 + ID || buf[0] != 0x9A)
    return false;

  temp     =  (int8_t)buf[1];
  voltage  = ((uint16_t)buf[4] | (uint16_t)buf[5] << 8) * 0.1f; // 0.1 V/LSB
  err      =  (uint16_t)buf[6] | (uint16_t)buf[7] << 8;
  return true;
}

// 封裝：一次檢查 ID 2
void checkMotor()
{
  float angle;  int8_t temp;  float volt;  uint16_t err;

  Serial.println(F("=== Motor #2 check ==="));
  if (readAngle(angle))
    Serial.printf("Angle : %.2f deg\n", angle);
  else
    Serial.println("Angle : No response");

  if (readStatus(temp, volt, err)) {
    Serial.printf("Temp  : %d °C\n", temp);
    Serial.printf("Volt  : %.1f V\n", volt);
    Serial.printf("Error : 0x%04X\n", err);
  } else {
    Serial.println("Status: No response");
  }
  Serial.println("=======================\n");
}

// ────────── Arduino 標準流程 ──────────
void setup()
{
  Serial.begin(115200);
  while (!Serial);

  if (CAN.begin(MCP_STDEXT, CAN_BAUD, MCP_8MHZ) != CAN_OK) {
    Serial.println("CAN init FAIL"); while (true);
  }
  CAN.setMode(MCP_NORMAL);
  Serial.println("CAN ready");

  checkMotor();            // 若僅需執行一次，呼叫完即可 deep‑sleep
  // esp_deep_sleep_start(); // ← 視板子決定是否結束程式
}

void loop()
{           // 每秒監控一次；不需要可刪掉 loop 全部
  delay(500);
  checkMotor(); 
}

