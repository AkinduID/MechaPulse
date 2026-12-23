# Device Firmware

The MechaPulse device firmware runs on an **ESP32** microcontroller using the **Arduino framework** and is built with **PlatformIO**. It connects to a WiFi network, publishes sensor telemetry to an MQTT broker, and is the foundation for future TinyML on-device inference.

---

## Table of Contents

- [Directory Structure](#directory-structure)
- [Hardware Requirements](#hardware-requirements)
- [Firmware Overview](#firmware-overview)
- [Configuration](#configuration)
- [Building and Flashing](#building-and-flashing)
- [MQTT Telemetry Format](#mqtt-telemetry-format)
- [Legacy Sketches](#legacy-sketches)
- [Dependencies](#dependencies)
- [Roadmap](#roadmap)

---

## Directory Structure

```
device-firmware/
├── src/
│   ├── main.cpp              # Firmware orchestration and publish schedule
│   ├── network.cpp           # WiFi and MQTT connectivity/reconnection
│   └── telemetry.cpp         # JSON telemetry serialization and publishing
├── inc/
│   ├── config.h              # Runtime/network settings
│   ├── network.h             # Network module interface
│   ├── secrets.example.h     # Local configuration template
│   └── telemetry.h           # Telemetry module interface
├── lib/                      # Private project libraries
├── legacy-sketches/
│   ├── mqtt/
│   │   └── mqtt.ino          # Basic MQTT publish sketch
│   └── mqttjson/
│       └── mqttjson.ino      # MQTT + JSON publish sketch
├── test/                     # PlatformIO unit tests
└── platformio.ini            # Build configuration
```

---

## Hardware Requirements

| Component | Specification |
|-----------|---------------|
| Microcontroller | ESP32 DevKit (any variant) |
| WiFi | 2.4 GHz 802.11 b/g/n (built-in to ESP32) |
| Microphone | MAX9814 analog microphone amplifier |
| Power | 5 V via USB or 3.3 V regulated supply |

### MAX9814 Wiring

Power the MAX9814 from **3.3 V** and connect its `GND` to ESP32 ground.
Connect `OUT` to **GPIO 34** (ADC1); leave the ESP32's WiFi active on ADC1.
The module's analog output is sampled at 16 kHz in 2048-sample windows.

The MAX9814's automatic gain control changes signal amplitude. Its `RMS`,
`Mean`, and FFT magnitude values therefore need calibration with recordings
from this exact sensor before relying on model predictions.

---

## Firmware Overview

The active firmware separates responsibilities across `inc/` interfaces and
`src/` implementations:

1. **`main.cpp`** initializes audio capture and the network, then captures and
   publishes a feature window once per second.
2. **`network.cpp`** maintains WiFi and MQTT connectivity, retries connections,
   and exposes a publish interface.
3. **`audio.cpp`** samples the MAX9814 ADC output, calculates RMS and mean
   absolute amplitude, and finds the three largest FFT bins.
4. **`telemetry.cpp`** publishes the eight named model features as JSON.

The MQTT feature topic defaults to `esp/test`. Configure the backend to connect
to the same broker and subscribe to that topic.

---

## Configuration

Create a local `inc/secrets.h` from `inc/secrets.example.h` and replace its
placeholder values before building. `inc/secrets.h` is ignored by Git.

> **Security note:** Credentials that were previously committed should be
> rotated at the WiFi/broker provider. Removing them from the current source
> does not remove them from Git history.

---

## Building and Flashing

### Prerequisites

Install PlatformIO Core:

```bash
uv tool install platformio
```

Or use the [PlatformIO IDE extension for VS Code](https://platformio.org/install/ide?install=vscode).

### Commands

```bash
cd device-firmware

# Compile the firmware
pio run

# Compile and upload to the connected ESP32
pio run --target upload

# Open the serial monitor (115200 baud)
pio device monitor --baud 115200
```

### Expected Serial Output

```
Connecting to WiFi
Connected to WiFi
Connecting to MQTT
Connected to MQTT
Sending telemetry to MQTT
{"device":"ESP32","sensorType":"MAX9814","sampleRate":16000,"sampleCount":2048,"features":{"RMS":...,"Mean":...,"MA1":...,"MA2":...,"MA3":...,"F1":...,"F2":...,"F3":...}}
Telemetry sent
```

---

## MQTT Telemetry Format

The firmware publishes JSON messages to the topic `esp/test`:

```json
{
  "device": "ESP32",
  "sensorType": "MAX9814",
  "sampleRate": 16000,
  "sampleCount": 2048,
  "features": {
    "RMS": 0.0,
    "Mean": 0.0,
    "MA1": 0.0,
    "MA2": 0.0,
    "MA3": 0.0,
    "F1": 0.0,
    "F2": 0.0,
    "F3": 0.0
  }
}
```

| Field | Type | Description |
|-------|------|-------------|
| `device` | string | Device identifier |
| `sensorType` | string | `MAX9814` microphone module |
| `sampleRate` / `sampleCount` | integer | ADC sample rate and samples per FFT window |
| `features` | object | The eight named model inputs |

---

## Legacy Sketches

The `legacy-sketches/` directory contains earlier Arduino `.ino` prototypes used during initial development:

| Sketch | Description |
|--------|-------------|
| `mqtt/mqtt.ino` | Connects to WiFi and MQTT, then continuously publishes temperature and humidity readings. |
| `mqttjson/mqttjson.ino` | Same as above but serializes data as a JSON object using ArduinoJson. |

These sketches are retained for historical reference and are not part of the active build.

---

## Dependencies

Declared in `platformio.ini` and resolved automatically by PlatformIO:

| Library | Purpose |
|---------|---------|
| `WiFi` (built-in ESP32) | WiFi connectivity |
| `PubSubClient` (`^2.8`) | MQTT client |
| `ArduinoJson` (`^6.21.5`) | JSON serialization |
| `arduinoFFT` (`^2.0.4`) | FFT feature extraction |

---

## Roadmap

| Feature | Status |
|---------|--------|
| WiFi + MQTT telemetry | ✅ Complete |
| MAX9814 ADC audio capture | ✅ Complete |
| On-device FFT feature extraction | ✅ Complete |
| TinyML inference (TensorFlow Lite) | 📋 Planned |
| SD card logging | 📋 Planned |
| OTA firmware updates | 📋 Planned |
