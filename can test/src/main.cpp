#include <SPI.h>
#include <mcp_can.h>

// ---- HW-184 MCP2515 pins ----

static constexpr int CAN_SCK  = 18; // iSCK
static constexpr int CAN_MISO = 19; // MISO(SO)
static constexpr int CAN_MOSI = 23; // MOSI(SI)
static constexpr int CAN_CS   = 5;  // SS / CS

MCP_CAN CAN0(CAN_CS);

void setup() {
    Serial.begin(115200);
    delay(1000);

    Serial.println();
    Serial.println("===== CAN Bus Init Test (ESP32 + MCP2515 HW-184) =====");
    Serial.println("SPI pins:");
    Serial.print("  SCK  = "); Serial.println(CAN_SCK);
    Serial.print("  MISO = "); Serial.println(CAN_MISO);
    Serial.print("  MOSI = "); Serial.println(CAN_MOSI);
    Serial.print("  CS   = "); Serial.println(CAN_CS);
    Serial.println("Make sure: VCC=5V, GND shared, SI→MOSI(23), SO→MISO(19)");
    Serial.println("------------------------------------------------------");

    // 明確指定 SPI 使用哪幾個腳位
    SPI.begin(CAN_SCK, CAN_MISO, CAN_MOSI, CAN_CS);

    byte status;

    // ① 先嘗試 8MHz 晶振
    Serial.println("Trying MCP2515 init @ 500kbps, 8MHz crystal...");
    status = CAN0.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ);

    if (status != CAN_OK) {
        Serial.print("  → Failed with MCP_8MHZ, Error Code: ");
        Serial.println(status);

        // ② 如果失敗，再試 16MHz（有些 HW-184 是 16MHz）
        Serial.println("Retrying MCP2515 init @ 500kbps, 16MHz crystal...");
        status = CAN0.begin(MCP_ANY, CAN_500KBPS, MCP_16MHZ);

        if (status != CAN_OK) {
            Serial.print("  → Still failed with MCP_16MHZ, Error Code: ");
            Serial.println(status);
            Serial.println("❌ MCP2515 Initialization Failed!");
            Serial.println("   → 請檢查：");
            Serial.println("     1) HW-184 是否接 5V 而不是 3.3V");
            Serial.println("     2) GND 是否與 ESP32 共地");
            Serial.println("     3) CS / SI / SO / SCK 腳位是否接對");
            Serial.println("     4) INT 腳是否接到 GPIO21（或程式一致）");
            // 不直接 return，讓 loop() 可以持續印警告
            return;
        } else {
            Serial.println("✅ MCP2515 Initialized Successfully with 16MHz crystal!");
        }
    } else {
        Serial.println("✅ MCP2515 Initialized Successfully with 8MHz crystal!");
    }

    CAN0.setMode(MCP_NORMAL);
    pinMode(CAN_INT_PIN, INPUT);

    Serial.println("CAN Bus is now in NORMAL mode.");
    Serial.println("如果之後要測收訊號，可以在 loop() 裡面加上讀取 INT + readMsgBuf()");
}

void loop() {

}
