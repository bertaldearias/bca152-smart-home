# BCA152 Smart Home

A two-device smart home built on ESP32 and ESP RainMaker. The devices can be
monitored (online/offline) in the RainMaker app, and the switch can be
controlled by Alexa voice commands ("turn on" / "turn off").

| Device | Board | Folder | Purpose |
|--------|-------|--------|---------|
| Smart Switch | ESP32 Dev Module | [`smart_switch/`](smart_switch/) | ON/OFF output controlled by app, Alexa, and button |
| Multisensor | ESP32-S3-DevKitC-1 | [`multisensor/`](multisensor/) | Reads environment sensors (DHT11, SHT31, LDR) |

Each folder is its own PlatformIO project with its own README. Always run
`cd smart_switch` or `cd multisensor` before `pio run`, not from the root.

## Table of Contents
1. [Demo Videos and Pictures](#demo-videos-and-pictures)
2. [MCU: How It Works](#1-mcu-how-it-works)
3. [FreeRTOS](#2-freertos)
4. [Firmware CI/CD](#3-firmware-cicd)
5. [Design and Development of ES/IoT](#4-design-and-development-of-esiot)
6. [Repository Structure](#repository-structure)
7. [Results](#results)

---

## Demo Videos and Pictures

All media is stored on Google Drive.

### Videos
| Demo | Link |
|------|------|
| Smart Switch controlled by Alexa ("turn on" / "turn off") | [Watch](PASTE_DRIVE_LINK_HERE) |
| Smart Switch controlled by the RainMaker app | [Watch](PASTE_DRIVE_LINK_HERE) |
| Physical button toggle | [Watch](PASTE_DRIVE_LINK_HERE) |
| Device online/offline in the RainMaker app | [Watch](PASTE_DRIVE_LINK_HERE) |
| Multisensor readings | [Watch](PASTE_DRIVE_LINK_HERE) |

### Pictures
| Picture | Link |
|---------|------|
| Smart Switch circuit (wiring) | [View](PASTE_DRIVE_LINK_HERE) |
| Multisensor circuit (wiring) | [View](PASTE_DRIVE_LINK_HERE) |
| RainMaker app: both devices online | [View](PASTE_DRIVE_LINK_HERE) |
| RainMaker app: a device offline | [View](PASTE_DRIVE_LINK_HERE) |
| Alexa app: Switch under All Devices | [View](PASTE_DRIVE_LINK_HERE) |
| Alexa voice command result | [View](PASTE_DRIVE_LINK_HERE) |
| Serial monitor log (MQTT Connected) | [View](PASTE_DRIVE_LINK_HERE) |

Full Drive folder: [Open folder](PASTE_DRIVE_LINK_HERE)

---

## 1. MCU: How It Works
A microcontroller (MCU) is a small computer on one chip: CPU, flash memory,
RAM, and peripherals (GPIO, ADC, I2C, UART, Wi-Fi, Bluetooth).

How it works in this project (ESP32):
1. **Boot:** the ROM bootloader starts, loads the second-stage bootloader from
   flash, which then checks and starts the application (from the `ota_0` or
   `ota_1` partition).
2. **Startup:** ESP-IDF initializes the system, starts FreeRTOS, and calls
   `app_main()`.
3. **Peripherals:**
   - **GPIO** drives the output (LED/relay) and reads the push button.
   - **ADC** reads analog sensors such as the LDR.
   - **I2C / digital pins** read digital sensors such as SHT31 and DHT11.
   - **Wi-Fi and BLE** handle provisioning and the cloud connection.
4. **Cloud:** the device connects to ESP RainMaker over MQTT, which is how
   online/offline status and commands (including Alexa) reach it.
5. **Storage:** settings and Wi-Fi credentials are kept in NVS (flash), so
   they survive a reboot.

## 2. FreeRTOS
FreeRTOS is the real-time operating system built into ESP-IDF. It lets the MCU
run several tasks "at the same time" through a scheduler.

Where it appears in this project:
- ESP-IDF starts `app_main()` as a FreeRTOS task.
- Wi-Fi, MQTT, and RainMaker each run in their own internal tasks.
- The button callback runs in the button library's task, so a click can toggle
  the output while the device is also talking to the cloud.
- `vTaskDelay()` is used for delays that do not block other tasks.

Core concepts:
| Concept | Meaning |
|---------|---------|
| Task | An independent function with its own stack and priority |
| Scheduler | Decides which task runs, based on priority |
| Queue | Safely passes data between tasks |
| Mutex / semaphore | Protects shared resources |
| Timer | Runs a function after a delay or periodically |

## 3. Firmware CI/CD
CI/CD automatically checks every change pushed to GitHub.

### Unit Testing
- Each PlatformIO project has a `test/` folder.
- Run tests with:

      pio test

- Sensor math and state logic are best tested separately from hardware, so
  they can run without the board.

### Static Code Analysis
- Static analysis finds bugs without running the code (unused variables,
  null pointers, buffer problems).
- Run with PlatformIO's built-in checker:

      pio check

### Build Check (CI)
- A GitHub Actions workflow can run the build, test, and check on every push,
  so broken firmware is caught before it reaches the board.
- Basic pipeline: **push -> `pio run` (build) -> `pio test` -> `pio check`**.

## 4. Design and Development of ES/IoT
An embedded/IoT system has four layers. This is how the project maps to them:

| Layer | In this project |
|-------|-----------------|
| Device (sensing and acting) | Smart Switch (LED output, button) and Multisensor (environment sensors) |
| Connectivity | Wi-Fi, BLE provisioning, MQTT |
| Cloud | ESP RainMaker (device state, online/offline, OTA, schedules, scenes) |
| Application | RainMaker mobile app and Amazon Alexa voice control |

Development flow used:
1. Define requirements (monitor devices, control by voice).
2. Pick hardware (ESP32 and ESP32-S3) and wire the components.
3. Write firmware (ESP-IDF through PlatformIO).
4. Provision to RainMaker and link Alexa.
5. Test (app, Alexa, button, offline/online).
6. Document (this README and the per-device READMEs).

## Repository Structure
    bca152-smart-home/
    |-- smart_switch/    Smart Switch firmware and README
    |-- multisensor/     Multisensor firmware
    `-- README.md        This file

## Results
- Both devices appear in the ESP RainMaker app with online/offline status.
- The Smart Switch is controlled by Alexa ("turn on" / "turn off").
- See the [Demo Videos and Pictures](#demo-videos-and-pictures) section for
  proof.