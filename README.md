# YoRHa Deauther

> ⚠️ **LEGAL NOTICE — Educational & authorized testing only.** Only use against networks you own
> or have explicit written permission to test. Unauthorized deauthentication attacks are illegal
> in most jurisdictions. The author assumes no liability for misuse. See [License](./LICENSE)
> and [Security Policy](./SECURITY.md).

> *A maximum-power ESP32 Wi-Fi deauther with a Nier-themed web interface*

[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32-orange)](https://platformio.org/)
[![Framework](https://img.shields.io/badge/Framework-Arduino-00979D)](https://github.com/espressif/arduino-esp32)
[![Author](https://img.shields.io/badge/Author-N4P1x-080808)](https://github.com/N4P1x)

---

## Overview

YoRHa Deauther is an ESP32-based Wi-Fi deauthentication tool that floods target access points with deauth frames, disconnecting all connected clients. It features a dark, monochrome web interface inspired by the *Nier: Automata* aesthetic (`#080808` background, dot-grid noise, corner bracket decorations, fade-in animations).

It operates in two attack modes:

| Mode | Description |
|------|-------------|
| **Single Network** | Locks onto one AP, chases every client packet with bidirectional deauth, plus periodic broadcast bursts |
| **All Networks** | Scans all 13 channels (5ms dwell time), broadcast-deauths everything in range |

## Features

### Attack Engine
- **Bidirectional deauth** — sends spoofed deauth from AP→client **and** client→AP simultaneously, defeating one-direction-only filters
- **Reason-code rotation** — rotates through 13 different IEEE 802.11 reason codes (1, 3–10, 12, 17, 23, 24) to bypass per-reason filtering
- **Unique sequence numbers** — each frame gets a monotonically incrementing sequence number, defeating duplicate-frame rejection
- **Dual-interface TX** — every frame transmitted on both `WIFI_IF_AP` and `WIFI_IF_STA` to maximise reception across different radios
- **Zero intra-burst delays** — all 8+ frames in a burst fire back-to-back with no `delay()` calls
- **Proactive barrage** — broadcast deauth burst fires every **200ms** to catch reconnecting devices
- **Reactive sniper** — promiscuous callback catches any client→AP packet and instantly fires 8 bidirectional deauths at that client

### Power Optimisations
| Tactic | Implementation | Effect |
|--------|---------------|--------|
| **CPU overclock** | `setCpuFrequencyMhz(240)` | 240 MHz ESP32 core |
| **Max TX power** | `esp_wifi_set_max_tx_power(78)` | 20 dBm output |
| **No modem sleep** | `esp_wifi_set_ps(WIFI_PS_NONE)` | Radio always awake |
| **IRAM callback** | `IRAM_ATTR` on promiscuous handler | No flash wait states |
| **Full capture filter** | `WIFI_PROMIS_FILTER_MASK_ALL` | Catch every frame type |

### Web Interface (Nier Theme)
- Dark background `#080808` with subtle radial dot-grid
- Desaturated white text `#d4d4d4`, light-weight sans-serif
- Corner bracket decorations (`::before` / `::after` pseudo-elements)
- Fade-in card animations via CSS `@keyframes`
- Custom slim scrollbar
- Auto-refreshing status (every 3s via `/api/status`)
- Live network list populated via `/api/networks` JSON endpoint

### Architecture
- **Object-oriented C++** — `Deauther`, `WiFiManager`, `WebInterface`, `Logger`, `Configuration` classes
- **SPIFFS-backed configuration** — settings persist across reboots
- **JSON REST API** — machine-readable status and network data
- **Serial console** — real-time log output at 115200 baud

## Hardware Requirements

| Component | Requirement |
|-----------|-------------|
| **Microcontroller** | ESP32 (any variant: DOIT DevKit v1, S3, C3) |
| **USB Cable** | Data-capable USB-micro (or USB-C for newer boards) |

No external antenna, SD card, or display needed.

## Installation

### Prerequisites

- [PlatformIO](https://platformio.org/install) (recommended)
- Or Arduino IDE with ESP32 board support

### PlatformIO (Quick Start)

```bash
# Clone the repository
git clone https://github.com/N4P1x/YoRHa-Deauther
cd esp32-deauther

# Build
pio run -e esp32doit-devkit-v1

# Upload
pio run -e esp32doit-devkit-v1 -t upload --upload-port /dev/ttyACM0

# Monitor serial output
pio device monitor -b 115200
```

### Arduino IDE

1. Add ESP32 board URL to preferences
2. Install `ArduinoJson` library (by bblanchon)
3. Copy `src/` and `include/` contents into a single sketch folder, or use the `.ino` wrapper

## Usage

1. Power the ESP32 — it creates an AP named **ESP32-Deauther** (or custom SSID from config)
2. Connect your phone/laptop to that Wi-Fi network
3. Open a browser to **http://192.168.4.1**

### Dashboard

| Section | What it does |
|---------|-------------|
| **Status indicator** | Shows `> INACTIVE` or `> ACTIVE` |
| **Stats cards** | ELIMINATED (clients disconnected), ATTACKS, NETWORKS |
| **SCAN** | Re-scans all Wi-Fi channels for visible networks |
| **SETTINGS** | Opens the configuration page |
| **Network selector** | Dropdown of all discovered networks |
| **Reason selector** | IEEE 802.11 deauth reason code |
| **DEAUTH** | Start single-network targeted attack |
| **DEAUTH ALL** | Start global attack on all networks |
| **STOP** | Halt all attacks and disable promiscuous mode |
| **Networks table** | #, SSID, BSSID, Channel, RSSI, Encryption |

### Attack Lifecycle

```
User clicks DEAUTH
       │
       ▼
  Phase 1: Broadcast deauth to FF:FF:FF:FF:FF:FF (kick everyone)
       │
  Phase 2: Targeted deauth with 3 different reason codes
       │
  Phase 3: Promiscuous mode ON → callback fires on every
           client→AP packet → bidirectional deauth
       │
  Every 200ms: broadcast deauth burst repeats
       │
User clicks STOP → promiscuous OFF
```

## Screenshots

### Dashboard (Inactive)

![Dashboard Inactive](img/screenshot_dashboard.png)

*Main dashboard showing the idle state with discovered networks and controls*

### Dashboard (Attack Active)

![Dashboard Active](img/screenshot_active.png)

*Active attack in progress — status shows `> ACTIVE`, eliminated counter climbing, current target highlighted*

### Settings Page

![Configuration](img/screenshot_config.png)

*SPIFFS-backed configuration page with AP SSID, password, and performance tuning*

> **Note:** These screenshots are styled mockups. The actual ESP32-rendered interface uses the same HTML/CSS and appears identical.

## Web API

The web interface exposes two JSON endpoints for programmatic access:

### `GET /api/status`

```json
{
  "attacking": true,
  "eliminated": 247,
  "networks": 12
}
```

### `GET /api/networks`

```json
[
  {
    "id": 0,
    "ssid": "HomeWiFi",
    "bssid": "AA:BB:CC:DD:EE:01",
    "channel": 6,
    "rssi": -45
  },
  {
    "id": 1,
    "ssid": "OfficeNet",
    "bssid": "AA:BB:CC:DD:EE:02",
    "channel": 1,
    "rssi": -67
  }
]
```

### Auto-refresh

The dashboard fetches `/api/status` every 3 seconds and `/api/networks` once on page load to populate the dropdown selector.

## File Structure

```
esp32-deauther/
├── include/
│   ├── configuration.h    # JSON-config singleton
│   ├── deauther.h         # Core engine + WiFiManager + Logger
│   └── webinterface.h     # HTTP handler + HTML builders
├── src/
│   ├── configuration.cpp  # SPIFFS load/save + JSON serialization
│   ├── deauther.cpp       # Deauth logic + IRAM callback
│   ├── main.cpp           # Setup + loop entry point
│   ├── webinterface.cpp   # Web server routes + Nier-themed HTML
│   └── wifimanager.cpp    # WiFi mode/scan/promiscuous wrappers
├── img/
│   ├── screenshot_dashboard.png
│   ├── screenshot_active.png
│   └── screenshot_config.png
├── definitions.h          # Compile-time constants
├── platformio.ini         # PlatformIO build configuration
└── README.md
```

## Configuration

### Compile-time (`definitions.h`)

| Constant | Default | Description |
|----------|---------|-------------|
| `AP_SSID` | `"ESP32-Deauther"` | Default AP name |
| `AP_PASS` | `"ChangeThisPassword"` | AP password (empty = open) |
| `CHANNEL_MAX` | `13` | Max Wi-Fi channel to scan |
| `NUM_FRAMES_PER_DEAUTH` | `16` | Frames per deauth burst |

### Runtime (Web UI → `/config`)

| Setting | Default | Description |
|---------|---------|-------------|
| AP SSID | `ESP32-Deauther` | Wi-Fi AP name |
| AP Password | *(empty)* | Leave empty for open network |
| Channel Scan Limit | `13` | Highest channel (1–14) |
| Channel Hop Delay | `5` | ms per channel in ALL mode |
| Deauth Frames/Burst | `4` | Frames per single burst |
| Broadcast Interval | `200` | ms between proactive bursts |

Settings persist in SPIFFS (`/config.json`) across reboots.

## How the Deauth Works

### 802.11 Deauthentication Frame

The deauth frame is a management frame with `frame_control = 0xC0`. Its structure:

```
┌─────────────────────────────────────────────┐
│ Frame Control (2)  │ 0xC0 0x00              │
│ Duration (2)        │ 0x00 0x00              │
│ Station MAC (6)     │ Target client / Bcast  │
│ Sender MAC (6)      │ AP MAC address         │
│ AP MAC (6)          │ AP MAC address         │
│ Seq Ctrl (2)        │ Fragment + Sequence #  │
│ Reason (2)          │ IEEE 802.11 reason code │
└─────────────────────────────────────────────┘
Total: 26 bytes
```

### Frame Rate & Distribution

When a client packet is detected:

```
Client packet arrives
        │
  Seq# = _seq_num++  (always unique)
        │
  ┌─────┴─────┐
  │ fireBoth to  │  AP → Client  (4 frames, varied reasons)
  │ fireBoth to  │  Client → AP (4 frames, varied reasons)
  └─────────────┘
        │
   Total: 8 frames fired instantly, zero delay
   All on both WIFI_IF_AP and WIFI_IF_STA
```

### Why It Works

1. **Bidirectional spoofing** — many Wi-Fi drivers only check deauth direction from AP→client. By also sending client→AP, we catch the ones that check the opposite
2. **Reason rotation** — some drivers/stacks ignore deauth with certain reason codes (e.g., reason 3 "LEAVING" is often silently dropped). We cycle through 13 different reasons
3. **Dual interface** — ESP32's two MAC instances each transmit the frame, effectively doubling the probability of reception
4. **IRAM callback** — the promiscuous handler runs directly from instruction RAM, avoiding flash cache misses that could drop packets at high throughput
5. **No delays** — back-to-back frame transmission saturates the channel before the target can process or filter

## Building for Different Boards

Edit `platformio.ini` or pass the correct environment:

```bash
# ESP32 DOIT DevKit v1 (default)
pio run -e esp32doit-devkit-v1

# ESP32-S3
pio run -e esp32-s3-devkitm-1

# ESP32-C3
pio run -e adafruit_qtpy_esp32c3
```

## License

This project is provided for **educational and security research purposes only**. Unauthorised use of deauthentication attacks against networks you do not own or have explicit permission to test is illegal in most jurisdictions.

---

---

**Author:** [N4P1x](https://github.com/N4P1x) &middot; sh3rb1n1@gmail.com

*"In the end, we're all just ghosts in the machine."*
