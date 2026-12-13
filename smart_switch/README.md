# Smart Switch (ESP32 + ESP RainMaker)

## Overview
The Smart Switch is an ESP32-based IoT device that turns an output ON/OFF
through the ESP RainMaker cloud. It can be controlled in three ways:

- ESP RainMaker mobile app
- Amazon Alexa voice commands (for example, "Alexa, turn on Switch")
- Physical push button on the board

The device reports its state to the cloud, so its online/offline status and
ON/OFF state can be monitored in the RainMaker app.

## Features
- Remote ON/OFF control through the RainMaker app and Alexa
- Physical button toggle (single click)
- Wi-Fi reset (hold button 3 s) and factory reset (hold button 10 s)
- Online/offline monitoring through the RainMaker MQTT connection
- Wi-Fi provisioning over BLE (security version 2) using a QR code
- OTA firmware update with application rollback enabled
- Schedules and scenes (up to 10 each) and timezone service
- Secure local control (security version 2)

## Hardware
| Component | Details |
|-----------|---------|
| Board | ESP32 Dev Module (`esp32dev`), 4 MB flash |
| Output | External LED on GPIO 18 (switch output) |
| Push button | GPIO 19, active low (other side to GND) |
| Status LED | None (LED type: No LED) |

### Wiring
| From | To |
|------|----|
| GPIO 18 | Current-limiting resistor, then LED anode |
| LED cathode | GND |
| GPIO 19 | Push button, other side of button to GND |

## Device Details
| Item | Value |
|------|-------|
| RainMaker node name | ESP RainMaker Device |
| RainMaker node type | Switch |
| Device name | Switch |
| Device type | `esp.device.switch` |
| Primary parameter | Power (boolean) |
| Default state | ON at boot |

## Software Environment
| Item | Value |
|------|-------|
| Framework | ESP-IDF 6.0.1 (through PlatformIO) |
| Target | ESP32 |
| Provisioning | BLE, security version 2, device name prefix `PROV` |
| Partition table | Custom, for 4 MB flash (see below) |
| Serial monitor | 115200 baud |

## Partition Table
| Name | Type | Offset | Size | Purpose |
|------|------|--------|------|---------|
| esp_secure_cert | 0x3F | 0xD000 | 8 KB | Secure certificate storage (encrypted) |
| nvs_key | data/nvs_keys | 0xF000 | 4 KB | NVS encryption keys (encrypted) |
| nvs | data/nvs | 0x10000 | 24 KB | Wi-Fi credentials and settings |
| otadata | data/ota | auto | 8 KB | Tracks the active OTA slot |
| phy_init | data/phy | auto | 4 KB | RF calibration data |
| ota_0 | app/ota_0 | 0x20000 | 1.875 MB | Firmware slot 0 |
| ota_1 | app/ota_1 | 0x200000 | 1.875 MB | Firmware slot 1 |
| reserved | 0x06 | 0x3E0000 | 104 KB | Reserved |
| fctry | data/nvs | 0x3FA000 | 24 KB | RainMaker factory credentials |

The two firmware slots allow safe OTA updates with rollback if the new
firmware fails to start.

## Software Structure
| File | Purpose |
|------|---------|
| `src/app_main.c` | NVS and Wi-Fi init, RainMaker node and device setup, cloud write callback, event handler |
| `src/app_driver.c` | Button handling, output GPIO control, LED indicator logic |
| `src/app_priv.h` | Shared definitions (default power state, driver function prototypes) |
| `src/Kconfig.projbuild` | Configurable GPIOs and LED type |
| `partitions.csv` | Custom partition table |
| `sdkconfig.defaults` | Default build settings (BLE provisioning, security, OTA rollback) |
| `sdkconfig.esp32dev` | Auto-generated build configuration (do not edit by hand) |

## Build and Flash
Run from inside the `smart_switch` folder, not the repository root:

    cd smart_switch
    pio run
    pio run -t upload
    pio device monitor

## Provisioning (Add the Device to RainMaker)
1. Install the **ESP RainMaker** app and log in.
2. Turn on Bluetooth on your phone (provisioning uses BLE).
3. Flash the device and open the serial monitor. A provisioning QR code
   appears in the log.
4. In the app, tap **+** (Add Device) and scan the QR code.
5. Enter your Wi-Fi credentials and wait until "Device Added Successfully".
6. The device appears as **Switch** on the Devices screen.

The provisioning window times out after 30 minutes. If provisioning fails,
reboot the board and try again.

## Alexa Integration
1. In the RainMaker app, go to **Settings > Voice Services > Amazon Alexa**
   and complete the account linking.
2. In the Alexa app, enable the RainMaker skill and discover devices.
3. **Switch** appears under **All Devices**.
4. Voice commands:
   - "Alexa, turn on Switch"
   - "Alexa, turn off Switch"

## Online / Offline Monitoring
The RainMaker app shows whether the device is online or offline. Unplugging
the board or losing Wi-Fi changes its status to offline. When power and Wi-Fi
return, it reconnects and shows online again.

## Testing
| Test | Expected result |
|------|-----------------|
| Toggle power in the RainMaker app | LED on GPIO 18 turns ON/OFF |
| Say "Alexa, turn off Switch" | LED turns OFF, app shows power OFF |
| Say "Alexa, turn on Switch" | LED turns ON, app shows power ON |
| Single click the physical button | LED toggles, app updates its state |
| Hold the button 3 s | Wi-Fi credentials reset, re-provisioning needed |
| Hold the button 10 s | Factory reset |
| Unplug the board | Device shows offline in the app |
| Plug the board back in | Device shows online again |

## Troubleshooting
- **Provisioning fails:** reboot the board and restart the process. Make sure
  Bluetooth is on.
- **Device not in Alexa:** confirm the RainMaker account linking, then run
  device discovery in the Alexa app.
- **Device shows offline:** check the Wi-Fi connection and the serial log for
  "MQTT Disconnected".
- **Cannot add the device again:** remove it from the RainMaker app first. The
  same device cannot be added twice.
- **Build errors:** make sure you run `pio run` inside `smart_switch`.