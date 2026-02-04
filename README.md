# nRF52840 Zephyr CSC

A Bluetooth Low Energy Cycling Speed and Cadence (CSC) sensor built on Zephyr RTOS for the nRF52840.

## Overview

This project implements a BLE CSC sensor that broadcasts wheel revolution data to cycling computers and smartphone apps (e.g., Strava, Wahoo, Garmin Connect). It uses a reed switch triggered by a magnet on the wheel to count revolutions and transmits the data over Bluetooth.


## Features

- Bluetooth Low Energy (BLE) Cycling Speed and Cadence Service
- Reed switch input for wheel revolution detection 
- Battery level monitoring via ADC
- USB CDC ACM console output
- Segger RTT debugging support

## Hardware Requirements

- **Board:** Nice!Nano / Pro Micro nRF52840 (or compatible)
- **Reed Switch:** Magnetic reed switch (normally open) on P0.22
- **Magnet:** Small magnet attached to wheel spoke
- **Battery:** 3.7V LiPo battery (optional, can run from USB)

## Software Requirements

- Zephyr RTOS v3.5+
- West build tool
- nRF Command Line Tools (for flashing)

## Pin Configuration

| Function | GPIO Pin | Notes |
|----------|----------|-------|
| Reed Switch | P0.22 | Pull-up, Active Low, Falling Edge IRQ |
| Battery ADC | VDDHDIV5 | Internal 1/5 divider, 12-bit resolution |

## Building

```bash
west build -b promicro_nrf52840 .
```

## Flashing

```bash
west flash
```

Or using nrfjprog:

```bash
nrfjprog --program build/zephyr/zephyr.hex --chiperase --verify --reset
```

## Configuration

Key settings in `prj.conf`:

| Option | Value | Description |
|--------|-------|-------------|
| `CONFIG_BT_DEVICE_NAME` | "Spasoye CSC" | BLE advertised name |
| `CONFIG_BT_DEVICE_APPEARANCE` | 1157 | CSC sensor appearance |
| `CONFIG_BT_BAS` | y | Battery Service enabled |
| `CONFIG_ADC` | y | ADC for battery monitoring |

### Bluetooth Settings

- Device Name: `Spasoye CSC`
- Device Appearance: Cycling Speed and Cadence Sensor (1157)

### Adjusting Debounce Time

Edit `src/reed_switch/reed_switch.h`:

```c
#define REED_SWITCH_DEBOUNCE_MS 20  // Adjust if needed
```

## Usage

1. Mount the reed switch on your bike frame near the wheel
2. Attach a magnet to a wheel spoke, aligned to pass the reed switch
3. Power on the device (USB or battery)
4. Open your cycling app and scan for "Spasoye CSC"
5. Pair and start riding - speed will be calculated from wheel revolutions

### Setting Wheel Circumference

Configure wheel circumference in your cycling app:
- 700x23c: 2096mm
- 700x25c: 2105mm
- 26" MTB: 2070mm
- 27.5" MTB: 2210mm

## Testing

1. Connect via USB and open serial console (115200 baud)
2. Use nRF Connect app to verify BLE advertising
3. Subscribe to CSC Measurement characteristic
4. Trigger reed switch manually - console shows event counts

## Project Structure

```
.
├── src/
│   ├── main.c                 # Application entry point
│   ├── bluetooth/
│   │   ├── ble_conn.c/h       # BLE connection management
│   │   └── ble_csc.c/h        # CSC service implementation
│   ├── reed_switch/
│   │   └── reed_switch.c/h    # Reed switch driver with debounce
│   └── battery/
│       └── battery.c/h        # Battery ADC measurement
├── boards/
│   └── promicro_nrf52840.overlay  # Devicetree overlay
├── prj.conf                   # Kconfig settings
└── CMakeLists.txt
```

## Troubleshooting

- **No BLE advertisement:** Check that Bluetooth is enabled and `ble_conn_init()` succeeds
- **Reed switch not counting:** Verify GPIO P0.22 connection, check magnet alignment
- **Erratic counts:** Increase `REED_SWITCH_DEBOUNCE_MS` value
- **Battery always 0%:** Ensure battery is connected to VDDH pin

## License

MIT License - See [LICENSE](LICENSE)

## Author

Ivan Spasic

## References

- [Bluetooth CSC Specification](https://www.bluetooth.com/specifications/specs/cycling-speed-and-cadence-service-1-0/)
- [Zephyr Documentation](https://docs.zephyrproject.org/)
- [nRF52840 Datasheet](https://www.nordicsemi.com/Products/nRF52840)
