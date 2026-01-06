# ESP32 Trigger Box

ESP32-S3 GPIO latency test and trigger output control system.

## Hardware

- **Board**: ESP32-S3-DevKitM-1
- **Self-test**: GPIO5 (output) ↔ GPIO4 (input) - connect these two pins together
- **Trigger outputs**: GPIO12 (LED), GPIO13 (TTL)

## Pin Configuration

| Pin | Function |
|-----|----------|
| GPIO4 | Self-test input |
| GPIO5 | Self-test output |
| GPIO12 | LED trigger output |
| GPIO13 | TTL trigger output |

## Serial Commands

| Command | Description |
|---------|-------------|
| `H` | Single LOW→HIGH latency test |
| `L` | Single HIGH→LOW latency test |
| `T` | Run full test (100 iterations) |
| `?` | Query GPIO status |
| `R` | Read GPIO4 input value |
| `1` | LED+TTL trigger ON |
| `0` | LED+TTL trigger OFF |
| `i` | Device info |

## Build & Upload

```bash
# Using PlatformIO CLI
pio run -t upload

# Monitor serial output
pio device monitor
```

## Python Test Tool

### Requirements

```bash
pip install pyserial numpy matplotlib
```

### Usage

```bash
cd python
python trigger_box.py /dev/cu.usbmodem1101
```

### Test Modes

1. **ESP32 built-in test** - Fast, runs 100 iterations on device
2. **Python batch test** - Customizable iterations, generates charts
3. **Single test** - Interactive manual testing

### Output

- Statistical analysis (mean, std, min, max, P50, P95, P99)
- Latency distribution chart (`latency_distribution.png`)
- CSV export (`latency_data.csv`)

## Expected Results

With GPIO5 and GPIO4 directly connected:

| Direction | Typical Latency |
|-----------|-----------------|
| LOW→HIGH | 1-2 µs |
| HIGH→LOW | 1-2 µs |

## Troubleshooting

- **No serial output**: Press RST button on ESP32, or check USB CDC settings in `platformio.ini`
- **Timeout errors**: Check GPIO4-GPIO5 connection
- **Port not found**: Check device connection, may need different port name
