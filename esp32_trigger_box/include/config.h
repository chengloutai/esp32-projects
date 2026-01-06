#ifndef CONFIG_H
#define CONFIG_H

// =============================================================================
// ESP32 Trigger Box - GPIO Configuration
// =============================================================================

// 觸發輸出 (給外部設備)
#define PIN_LED_TRIGGER   12   // LED 觸發 (Camera)
#define PIN_TTL_OUTPUT    13   // TTL 輸出 (EMG/Cygnus)

// 自測用 GPIO 短路測試
// ESP32-S3 ADC1 支援: GPIO1-10
// 使用 GPIO5 (輸出) → GPIO4 (ADC1_CH3 輸入)
#define PIN_SELF_TEST_OUT 5    // 自測輸出
#define PIN_SELF_TEST_IN  4    // 自測輸入 (ADC1_CH3)

// 狀態 LED
#define PIN_STATUS_LED    48   // 板載 RGB LED (ESP32-S3-DevKitM-1)

// Serial 配置
#define SERIAL_BAUD       115200

// ADC 配置
#define ADC_RESOLUTION    12   // 12-bit ADC (0-4095)

#endif // CONFIG_H
