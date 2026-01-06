#include <SPI.h>
#include "mcp_can.h"

constexpr uint8_t CAN_CS_PIN     = 5;     // 片選腳
constexpr uint8_t MAX_DEVICE_ID  = 32;    // 協定允許 1~32
MCP_CAN CAN(CAN_CS_PIN);

// 解析回傳角度（0.01°）
uint16_t decodeAngle(const uint8_t *buf) {
  return (uint16_t)buf[1] | (uint16_t(buf[2]) << 8);   // little‑endian
}

void scanCanDevices() {
  Serial.println("🔍 開始掃描 CAN 伺服電機…");
  for (uint8_t id = 1; id <= MAX_DEVICE_ID; ++id) {

    /* ---------- 1. 發出單機「讀角度」命令 ---------- */
    const uint8_t reqBuf[8] = { 0x92, 0, 0, 0, 0, 0, 0, 0 };
    const uint16_t txId = 0x140 + id;          // 單機命令 ID
    if (CAN.sendMsgBuf(txId, 0, 8, reqBuf) != CAN_OK) {
      Serial.printf("⚠️  送到 ID %u 失敗\n", id);
      continue;
    }

    /* ---------- 2. 等待回應（最長 3 ms） ---------- */
    const uint32_t tStart = millis();
    while (millis() - tStart < 3) {            // 超時視需要調整
      if (CAN.checkReceive() == CAN_MSGAVAIL) {
        unsigned long rxId; byte len; uint8_t buf[8];
        CAN.readMsgBuf(&rxId, &len, buf);

        if (rxId == (0x240 + id) && buf[0] == 0x92) {
          uint16_t ang = decodeAngle(buf);
          Serial.printf("✅ ID %2u ‑ 角度 %.2f° (raw=%u)\n", id, ang * 0.01f, ang);
        }
      }
    }
  }
  Serial.println("🔍 掃描結束");
}

void setup() {
  Serial.begin(115200);
  while (!Serial);

  if (CAN.begin(MCP_STDEXT, CAN_1000KBPS, MCP_8MHZ) != CAN_OK) {
    Serial.println("❌ CAN 初始化失敗");  while (1) delay(100);
  }
  CAN.setMode(MCP_NORMAL);
  Serial.println("✅ CAN 初始化完成\n");
  scanCanDevices();
}

void loop() {
  // 如需持續監聽，可在此處 readMsgBuf()。
}
