#include <Arduino.h>
#include <ESP32SPISlave.h>

ESP32SPISlave spi;

// ─── Pipeline buffer ───────────────────────────────
volatile uint16_t pipe[2] = {0x0000, 0x0000};

// ─── 將收到的 16‑bit 指令轉成 16‑bit 回應 ────────────
uint16_t buildResponse(uint16_t cmd)
{
  uint8_t op = cmd >> 14;          // 取前 2 bit 判斷指令類型
  switch (op) {
    case 0b00:                     // CONVERT(C)
      // 這裡用虛擬 ADC 值示範；真實應改為您的資料
      return (cmd & 0x003F) | 0x8000;   // 把通道號放低 6 bit
    case 0b10:                     // WRITE(R,D)
      return 0xFF00 | (cmd & 0x00FF);   // 依文件回 echo
    case 0b11:                     // READ(R)
      return 0x0000;               // demo：所有暫存器回 0
    default:                       // 其餘/未知指令
      return 0x0001;               // MSB=0, 其餘 0
  }
}

// ─── SPI 交換完成中斷回呼 ──────────────────────────
void onTransaction(void *arg)
{
  uint16_t rxWord = spi.getData16();  // 拿到 MOSI 16‑bit
  uint16_t txWord = pipe[0];         // 取出 pipeline 最老資料
  spi.setData16(txWord);             // 立即載入本次要送的

  // Pipeline → 往前推一格
  pipe[0] = pipe[1];
  pipe[1] = buildResponse(rxWord);   // 把最新回應放末端
}

void setup()
{
  Serial.begin(115200);

  spi.setDataMode(SPI_MODE0);        // CPOL=0, CPHA=0
  spi.setBitOrder(MSBFIRST);
  spi.setQueueSize(1);               // 每次只處理 1 word
  spi.onTransaction(onTransaction, nullptr);

  // 指定 HSPI 腳位 (可改 VSPI)
  spi.begin(HSPI,
            /*SCLK*/ 14,
            /*MISO*/ 12,
            /*MOSI*/ 13,
            /*SS  */ 15);
}

void loop()
{
  // 主迴圈可做其他低速工作；所有收發在中斷中完成
}
