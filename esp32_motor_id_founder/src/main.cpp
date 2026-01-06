#include <SPI.h>
#include "mcp_can.h"

// ========================
// CAN 設定
// ========================
constexpr uint8_t CAN_CS_PIN    = 5;
constexpr uint32_t CAN_BAUDRATE = CAN_1000KBPS;
constexpr uint8_t  MCP_CLOCK    = MCP_8MHZ;

constexpr int SPI_SCK  = 18;
constexpr int SPI_MISO = 19;
constexpr int SPI_MOSI = 23;

MCP_CAN CAN(CAN_CS_PIN);

// ========================
// 掃描範圍
// ========================
constexpr uint8_t SCAN_MIN_ID = 0;
constexpr uint8_t SCAN_MAX_ID = 32;

// ========================
// 傳送查詢封包
// ========================
void sendRequest(uint8_t motorId) {
  uint8_t data[8] = {0x9A,0,0,0,0,0,0,0};
  uint32_t canId = 0x140 + motorId;

  CAN.sendMsgBuf(canId, 0, 8, data);

  // 印出 TX frame（你要求的格式）
  Serial.print("[TX] ID=0x");
  Serial.print(canId, HEX);
  Serial.print(" DLC=8 DATA=");
  for (int i=0;i<8;i++){
    if (data[i] < 16) Serial.print("0");
    Serial.print(data[i], HEX);
    Serial.print(" ");
  }
  Serial.println();
}


void sendSpeedCommand(uint8_t motorId, float speed_dps) {

  // --- 速度轉換 ---
  int32_t sp = (int32_t)(speed_dps * 100.0f);  // 10 dps → 1000 → 0x3E8

  uint8_t data[8];
  data[0] = 0xA2;   // 速度命令
  data[1] = 0x00;
  data[2] = 0x00;
  data[3] = 0x00;
  data[4] = (uint8_t)(sp & 0xFF);
  data[5] = (uint8_t)((sp >> 8) & 0xFF);
  data[6] = (uint8_t)((sp >> 16) & 0xFF);
  data[7] = (uint8_t)((sp >> 24) & 0xFF);

  uint32_t canId = 0x140 + motorId;

  // --- 寄送 CAN ---
  CAN.sendMsgBuf(canId, 0, 8, data);

  // --- 列印格式（你要求的形式） ---
  Serial.print("[TX] ID=0x");
  Serial.print(canId, HEX);
  Serial.print(" DLC=8 DATA=");

  for (int i = 0; i < 8; i++) {
    if (data[i] < 16) Serial.print("0");
    Serial.print(data[i], HEX);
    Serial.print(" ");
  }
  Serial.println();
}

// ========================
// 列印收到的封包（原始格式）
// ========================
void printFrame(unsigned long id, uint8_t len, uint8_t *buf) {

  Serial.print("[RX] ID=0x");
  Serial.print(id, HEX);
  Serial.print(" DLC=");
  Serial.print(len);
  Serial.print(" DATA=");

  for (int i=0;i<len;i++){
    if (buf[i] < 16) Serial.print("0");
    Serial.print(buf[i], HEX);
    Serial.print(" ");
  }
  Serial.println();
}

// ========================
// 初始化
// ========================
void setup() {
  Serial.begin(230400);

  SPI.begin(SPI_SCK, SPI_MISO, SPI_MOSI, CAN_CS_PIN);

  if (CAN.begin(MCP_STDEXT, CAN_BAUDRATE, MCP_CLOCK) != CAN_OK) {
    Serial.println("CAN init FAILED");
    while(1);
  }

  CAN.setMode(MCP_NORMAL);

  Serial.println("===== MOTOR SCAN START =====");
}

// ========================
// 主迴圈
// ========================
void loop() {

  for (uint8_t id = SCAN_MIN_ID; id <= SCAN_MAX_ID; id++) {

    sendSpeedCommand(id,10);          // 送出查詢
    uint32_t start = millis();

    // 等 1 秒，期間把所有收到的 frame 印出
    while (millis() - start < 1000) {

      if (CAN.checkReceive() == CAN_MSGAVAIL) {

        unsigned long rxId;
        uint8_t len;
        uint8_t buf[8];
        CAN.readMsgBuf(&rxId, &len, buf);

        printFrame(rxId, len, buf); // 原始印出，不解析
      }
    }

    Serial.println("--------------------------------------");
  }

  Serial.println("===== SCAN COMPLETE =====");
  while(1);
}
