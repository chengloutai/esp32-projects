# ESP32 Projects Collection

A collection of ESP32/ESP32-S3/ESP32-C3 projects for various applications.

## Projects

| Project | Description | Board |
|---------|-------------|-------|
| [esp32_trigger_box](esp32_trigger_box/) | GPIO latency test & trigger output system | ESP32-S3 |
| [esp32_delay_test_new](esp32_delay_test_new/) | GPIO delay measurement tool | ESP32-S3 |
| [esp32_adc_ads1256](esp32_adc_ads1256/) | High precision ADC with ADS1256 | ESP32-S3 |
| [Exo_pos_can](Exo_pos_can/) | Exoskeleton position control via CAN | ESP32 |
| [esp32_motor_control](esp32_motor_control/) | Motor control system | ESP32 |
| [esp32_c3 motor_control](esp32_c3%20motor_control/) | Motor control for ESP32-C3 | ESP32-C3 |
| [EMG-arduino](EMG-arduino/) | EMG signal processing | ESP32 |
| [mpu-CAN-bus](mpu-CAN-bus/) | MPU sensor with CAN bus | ESP32 |
| [can test](can%20test/) | CAN bus testing | ESP32 |
| [esp32_SPI_slave](esp32_SPI_slave/) | SPI slave implementation | ESP32 |
| [esp32_json](esp32_json/) | JSON parsing examples | ESP32 |
| [w5500_ethernet](w5500_ethernet/) | W5500 Ethernet module | ESP32 |
| [esp32-ethernet](esp32-ethernet/) | Ethernet communication | ESP32 |

## Requirements

- [PlatformIO](https://platformio.org/)
- ESP32/ESP32-S3/ESP32-C3 development board

## Quick Start

```bash
# Clone the repository
git clone https://github.com/YOUR_USERNAME/esp32-projects.git

# Navigate to a project
cd esp32-projects/esp32_trigger_box

# Build and upload
pio run -t upload

# Monitor serial output
pio device monitor
```

## License

MIT License
