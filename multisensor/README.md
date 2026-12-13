# Multisensor (ESP32-S3 + ESP RainMaker)

## Overview
The Multisensor is an ESP32-S3 IoT device that measures temperature, humidity,
and light status, and reports them to the ESP RainMaker cloud. The values can
be viewed in the ESP RainMaker mobile app, and the app also shows whether the
device is online or offline.

The Multisensor is monitor-only. It has no controllable output.

## Features
- Temperature and humidity measurement with an SHT31 sensor (I2C, CRC-checked)
- Light status ("Bright" or "Dark") from a digital LDR module
- Cloud reporting to RainMaker (read-only parameters)
- Online/offline monitoring through the RainMaker MQTT connection
- Wi-Fi provisioning with a QR code in the RainMaker app
- OTA firmware update
- BOOT button: hold 3 s for Wi-Fi reset, hold 10 s for factory reset

## Hardware
| Component | Details |
|-----------|---------|
| Board | ESP32-S3-DevKitC-1 (16 MB flash setting) |
| Temperature/humidity sensor | SHT31 (I2C address 0x44) |
| Light sensor | LDR module with digital output (DO pin) |
| Reset button | BOOT button on the board (GPIO 0) |

### Wiring
| From | To |
|------|----|
| SHT31 SDA | GPIO 8 |
| SHT31 SCL | GPIO 9 |
| SHT31 VCC | 3.3V |
| SHT31 GND | GND |
| LDR module DO | GPIO 4 |
| LDR module VCC | 3.3V |
| LDR module GND | GND |

The LDR module has a potentiometer that sets the brightness threshold, which
decides when the DO pin switches between HIGH and LOW.

## Device Details
| Item | Value |
|------|-------|
| RainMaker node name | ESP32-S3 Multisensor |
| RainMaker node type | Multisensor |
| Device name | Multisensor |
| Parameters (all read-only) | Temperature, Humidity, Light Status |
| Primary parameter | Temperature |

## How It Works
1. At startup the device initializes NVS, Wi-Fi, the BOOT reset button, the
   SHT31, and the LDR.
2. It creates the RainMaker node and the Multisensor device with its three
   parameters, then enables OTA and starts the RainMaker agent.
3. After Wi-Fi is connected, `sensor_task` (a FreeRTOS task) runs forever:
   - Every **5 seconds** it reads the SHT31 and the LDR.
   - Every **30 seconds** it reports to RainMaker, and only the values that
     changed since the last report.
4. If an SHT31 read fails (bus error or CRC error), the error is logged and
   the old value is not reported.

### SHT31 reading
1. Send the measurement command `0x24 0x00` to address `0x44` (100 kHz I2C).
2. Wait 20 ms.
3. Read 6 bytes: temperature (2 bytes + CRC) and humidity (2 bytes + CRC).
4. Verify both CRC-8 values (polynomial 0x31, start value 0xFF).
5. Convert the raw 16-bit values:
   - Temperature (C) = -45 + 175 x raw / 65535
   - Humidity (%RH) = 100 x raw / 65535

### LDR reading
GPIO 4 is read as a digital input. The result is compared with
`LDR_BRIGHT_LEVEL` in `ldr.c`:
- LOW (0): "Bright"
- HIGH (1): "Dark"

## Software Structure
| File | Purpose |
|------|---------|
| `src/main.c` | App entry point: NVS, Wi-Fi, RainMaker node and device, `sensor_task` |
| `src/sht31.c`, `src/sht31.h` | SHT31 driver (I2C, CRC check, conversion) |
| `src/ldr.c`, `src/ldr.h` | Digital LDR driver (GPIO 4) |
| `src/CMakeLists.txt` | Lists the source files and components that are built |
| `src/dht11.c`, `src/dht11.h` | Old DHT11 driver, replaced by the SHT31. Not built (not listed in `src/CMakeLists.txt`) |
| `scripts/generate_certs.py` | PlatformIO pre-build script |
| `platformio.ini` | Board and build settings |
| `CMakeLists.txt` | Project build file, lists the ESP RainMaker component paths |

### Built source files
`main.c`, `sht31.c`, `ldr.c`

### Components used
| Component | Used for |
|-----------|----------|
| `esp_driver_gpio` | LDR input and BOOT button |
| `esp_driver_i2c` | SHT31 on the I2C bus |
| `esp_timer` | Timing |
| `esp_event` | Event handling |
| `nvs_flash` | Flash storage (Wi-Fi credentials) |
| `esp_rainmaker` | RainMaker node, device, parameters, OTA |
| `rmaker_app_network` | Wi-Fi provisioning and connection |
| `rmaker_app_reset` | BOOT button Wi-Fi and factory reset |
| `button` | Button driver (`iot_button`) |

## Build Settings
| Item | Value |
|------|-------|
| Platform | espressif32 |
| Board | `esp32-s3-devkitc-1` |
| Framework | ESP-IDF |
| Flash size | 16 MB |
| Partition table | `partitions.csv` |
| Monitor speed | 115200 baud |

## Build and Flash
The root `CMakeLists.txt` points to the ESP RainMaker library with absolute
paths:

    C:/SCHOOL_WORKS/BCA152/esp-rainmaker/...

If you clone this repository on another computer, clone
[esp-rainmaker](https://github.com/espressif/esp-rainmaker) and change those
paths in `CMakeLists.txt` to match your folders.

Run from inside the `multisensor` folder, not the repository root:

    cd multisensor
    pio run
    pio run -t upload
    pio device monitor

## Provisioning (Add the Device to RainMaker)
1. Install the **ESP RainMaker** app and log in.
2. Turn on Bluetooth on your phone (RainMaker provisioning uses BLE by default).
3. Flash the device and open the serial monitor. A provisioning QR code
   appears in the log.
4. In the app, tap **+** (Add Device) and scan the QR code.
5. Enter your Wi-Fi credentials and wait for "Device Added Successfully".
6. The device appears as **Multisensor** on the Devices screen.

The sensor task starts only after the network is connected, so no sensor
readings appear in the log until the device is provisioned and online.

## Alexa
The Multisensor has no RainMaker device type, so it is a monitoring device for
the RainMaker app and is not controlled by Alexa. Voice control (turn on/off)
is done with the Smart Switch.

## Online / Offline Monitoring
The RainMaker app shows whether the Multisensor is online or offline.
Unplugging the board or losing Wi-Fi changes its status to offline. When power
and Wi-Fi return, it reconnects and shows online again.

## Testing
| Test | Expected result |
|------|-----------------|
| Open the serial monitor after provisioning | Logs "Temperature", "Humidity", and "Light Status" every 5 s |
| Breathe on or warm the SHT31 | Temperature and humidity increase in the log |
| Wait up to 30 s | Values update in the RainMaker app |
| Cover the LDR module | Light Status changes to "Dark" |
| Shine a light on the LDR module | Light Status changes to "Bright" |
| Unplug the board | Device shows offline in the app |
| Plug the board back in | Device shows online again |
| Hold BOOT 3 s | Wi-Fi credentials reset |
| Hold BOOT 10 s | Factory reset |

## Troubleshooting
- **"SHT31 read failed" in the log:** check SDA (GPIO 8), SCL (GPIO 9), power,
  and that the sensor address is 0x44.
- **"CRC verification failed":** loose wire or noise on the I2C lines.
  Re-check the connections.
- **Light Status is reversed:** change `LDR_BRIGHT_LEVEL` in `ldr.c` (0 to 1,
  or 1 to 0), then rebuild. You can also adjust the potentiometer on the
  module.
- **No values in the app:** wait up to 30 s, because values are sent only
  when they changed since the last report.
- **No sensor logs after boot:** the device is not provisioned or not
  connected to Wi-Fi yet.
- **Cannot add the device again:** remove it from the RainMaker app first.
- **Build errors about esp-rainmaker:** check the paths in `CMakeLists.txt`.
- **Build errors:** make sure you run `pio run` inside `multisensor`.