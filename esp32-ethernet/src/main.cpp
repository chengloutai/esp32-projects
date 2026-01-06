#include <SPI.h>
#include <EthernetENC.h>

// MAC address 可自訂，但要唯一
byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };

// 靜態 IP 設定：ESP32 為 .101.2，電腦為 .101.1
#define MYIPADDR IPAddress(192, 168, 101, 2)
#define MYIPMASK IPAddress(255, 255, 255, 0)
#define MYDNS    IPAddress(192, 168, 101, 1)
#define MYGW     IPAddress(192, 168, 101, 1)

void setup() {
  Serial.begin(115200);
  while (!Serial);

  Serial.println("🌐 初始化 Ethernet");

  Ethernet.init(5);  // CS 腳位視你接線而定

  Ethernet.begin(mac, MYIPADDR, MYDNS, MYGW, MYIPMASK);

  if (Ethernet.linkStatus() == LinkON) {
    Serial.print("✅ 已連接，ESP32 IP: ");
    Serial.println(Ethernet.localIP());
  } else {
    Serial.println("❌ Ethernet 無法連線");
  }
}

void loop() {}
