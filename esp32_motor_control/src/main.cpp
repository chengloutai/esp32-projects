#include <SPI.h>
#include "mcp_can.h"

// ───── 使用者可調常數 ───────────────────────────────
constexpr uint8_t  CAN_CS_PIN   = 5;            // MCP2515 CS 腳位
constexpr uint32_t CAN_BAUD     = CAN_1000KBPS; // 1 Mbps
constexpr uint8_t  MOTOR_ID     = 2;            // 目標電機 ID
constexpr float    SPEED_DPS    = 120.0f;       // 目標轉速 120 °/s
constexpr uint32_t RUN_TIME_MS  = 5000;         // 運轉 5 秒
// ───────────────────────────────────────────────────

MCP_CAN CAN(CAN_CS_PIN);

// 送速度閉環指令 (0xA2)
void sendSpeed(uint8_t id, float speed_dps)
{
  int32_t sp = int32_t(speed_dps * 100);        // 0.01 deg/s /LSB
  uint8_t f[8] = {
    0xA2, 0, 0, 0,                              // Cmd + 保留
    uint8_t(sp), uint8_t(sp >> 8),
    uint8_t(sp >> 16), uint8_t(sp >> 24)
  };
  CAN.sendMsgBuf(0x140 + id, 0, 8, f);
}

// 立即停止並保持力矩 (0x81)
void sendStop(uint8_t id)
{
  uint8_t f[8] = {0x81, 0, 0, 0, 0, 0, 0, 0};
  CAN.sendMsgBuf(0x140 + id, 0, 8, f);
}

// 程式結束：ESP32 進深睡，其餘 MCU 則 exit(0)
void endProgram()
{
  Serial.println(F("✔ Demo finished. Going to sleep…"));
#ifdef ARDUINO_ARCH_ESP32
  esp_deep_sleep_start();
#else
  exit(0);
#endif
}

void setup()
{
  Serial.begin(115200);
  while (!Serial);

  Serial.println(F("== RMD Servo Speed Demo =="));

  if (CAN.begin(MCP_STDEXT, CAN_BAUD, MCP_8MHZ) != CAN_OK) {
    Serial.println(F("CAN init FAIL"));  while (true);
  }
  CAN.setMode(MCP_NORMAL);
  Serial.println(F("CAN init OK"));
}

void loop()
{
  // 1. 以正轉 SPEED_DPS 運轉
  Serial.printf("Run +%.1f deg/s for %.1f s\n", SPEED_DPS, RUN_TIME_MS / 1000.0);
  sendSpeed(MOTOR_ID, SPEED_DPS);
  delay(RUN_TIME_MS);

  // 2. 停止並結束
  Serial.println(F("Stop & hold"));
  sendStop(MOTOR_ID);

  endProgram();              // 不再回到 loop()
}
