# Pico Air Mouse 🖱️✈️

A high-performance, Plug & Play USB HID "Air Mouse" built from scratch using a Raspberry Pi Pico (RP2040) and an MPU6050 6-axis motion tracking sensor. 

[INSERT_YOUR_GIF_HERE.gif]
*(Add a short GIF here showing the device in your hand controlling the PC cursor)*

## 🚀 Key Features

* **True Plug & Play:** Acts as a standard USB HID Mouse. No custom drivers or desktop software required (works on Windows, macOS, Linux, and Android).
* **Gaming-Grade Responsiveness:** Custom USB descriptors configure the device for a **1000 Hz polling rate (1ms interval)**.
* **Custom DSP Filtering:** Implements an Exponential Moving Average (EMA) filter to aggressively eliminate sensor noise and hand jitter without sacrificing latency.
* **Auto-Calibration & Deadzone:** Performs a 500-sample silent background calibration upon startup to calculate the gravity offset, paired with a custom deadzone algorithm to keep the cursor perfectly still when resting.
* **Hardware Input:** Full support for Left and Right clicks using standard tactile switches with internal pull-up resistors.

## 🛠️ Hardware Requirements

* 1x **Raspberry Pi Pico** (RP2040)
* 1x **MPU6050** (Accelerometer + Gyroscope module)
* 2x **Tactile Switches** (For Left/Right Click)
* Breadboard & Jumper wires
* Micro-USB cable

## ⚡ Wiring Guide (Pinout)

Communication with the MPU6050 is handled via the hardware I2C0 bus at 400 kHz.

| MPU6050 / Component | Raspberry Pi Pico Pin | Function |
| :--- | :--- | :--- |
| **VCC** | 3V3 OUT (Pin 36) | Power Supply |
| **GND** | Any GND (e.g., Pin 38) | Common Ground |
| **SDA** | GP4 (Pin 6) | I2C0 Data |
| **SCL** | GP5 (Pin 7) | I2C0 Clock |
| **Left Button** | GP14 (Pin 19) | Left Click (Active LOW) |
| **Right Button** | GP15 (Pin 20) | Right Click (Active LOW) |
| Button GNDs | Any GND | Close circuit on press |

## ⚙️ How to Build (From Source)

This project uses the official Raspberry Pi Pico C/C++ SDK and TinyUSB.

1. Install the [Pico SDK](https://github.com/raspberrypi/pico-sdk) and CMake.
2. Clone this repository:
   ```bash
   git clone [https://github.com/YOUR_USERNAME/PicoAirMouse.git](https://github.com/YOUR_USERNAME/PicoAirMouse.git)
   cd PicoAirMouse