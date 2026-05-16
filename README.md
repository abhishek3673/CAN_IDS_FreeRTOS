# Automotive CAN Bus Logger & Intrusion Detection System

ESP32-based two-node hardware project simulating automotive CAN bus communication with real-time intrusion detection, FreeRTOS multitasking, and OLED alerting.

---

## Hardware

| Component | Role |
|---|---|
| ESP32 DevKit v1 (×2) | Node A: Transmitter/Fault Injector · Node B: Logger/IDS |
| MCP2515 + TJA1050 (×2) | CAN controller + transceiver |
| SSD1306 OLED 128×64 | Real-time display on Node B |
| 120Ω resistors (×2) | CAN bus termination |

---

## Architecture — Node B (FreeRTOS)
MCP2515 HW
│
[task_can_rx]  Priority=HIGH  ──xQueue──► [task_ids]  Priority=HIGH
│
┌───────────┘
▼
[task_display]  Priority=LOW  (oledMutex)
[task_serial]   Priority=LOW

| Task | Priority | Job |
|---|---|---|
| `task_can_rx` | High | Read MCP2515, push frames to queue |
| `task_ids` | High | Whitelist/flood/replay detection |
| `task_display` | Low | SSD1306 OLED update via mutex |
| `task_serial` | Low | Serial log for Python monitoring |

---

## IDS Features

### 1. Fake ID Detection
Whitelist of valid OBD-II CAN IDs: `0x0C0` `0x0D0` `0x110` `0x130`  
Any unknown ID → immediate OLED alert.

### 2. CAN Flood Detection
Packet rate tracked per 1-second window.  
Exceeds threshold (30 pkts/sec) → flood alert.

### 3. Replay Attack Detection
Per-ID tracker stores last frame data.  
Same data repeated 5+ times → replay alert.

---

## Attack Simulation — Node A Serial Menu
1 - Normal OBD-II traffic (RPM, Speed, Throttle, Coolant)
2 - Fake ID injection (0xDEAD)
3 - Replay attack (10× same frame)
4 - CAN flood (100 packets, 5ms gap)
5 - Continuous normal mode

---

## OBD-II Frames Simulated

| CAN ID | Signal | Example Value |
|---|---|---|
| `0x0C0` | Engine RPM | 2000 RPM |
| `0x0D0` | Vehicle Speed | 60 km/h |
| `0x110` | Throttle Position | 30% |
| `0x130` | Coolant Temperature | 90°C |

---

## Wiring

### SPI (both nodes)
| ESP32 GPIO | MCP2515 Pin |
|---|---|
| GPIO 23 | SI (MOSI) |
| GPIO 19 | SO (MISO) |
| GPIO 18 | SCK |
| GPIO 5 | CS |
| GPIO 4 | INT |

### I2C — OLED (Node B only)
| ESP32 GPIO | OLED Pin |
|---|---|
| GPIO 21 | SDA |
| GPIO 22 | SCL |

### CAN Bus
Node A CANH ══twisted══ Node B CANH
Node A CANL ══twisted══ Node B CANL
Node A GND  ─────────── Node B GND
120Ω across CANH/CANL at each end (J1 jumper on HW-184)

---

## Libraries
mcp_can          by coryjfowler   — CAN controller driver
Adafruit SSD1306                  — OLED display
Adafruit GFX                      — Graphics primitives
FreeRTOS         built-in          — ESP32 Arduino core, no install

---

## Python Serial Monitor

`python_logger/can_logger.py` — logs all Node B serial output to timestamped CSV.

```bash
pip install pyserial
python python_logger/can_logger.py --port COM3 --baud 115200
# Linux/Mac: --port /dev/ttyUSB0
```

Output: `can_log_YYYYMMDD_HHMMSS.csv`

---

## Folder Structure
CAN_IDS_FreeRTOS/
├── NodeA_FaultInjector/
│   └── NodeA_FaultInjector.ino
├── NodeB_IDS/
│   ├── NodeB_IDS.ino
│   ├── shared.h
│   ├── can_rx_task.h
│   ├── ids_task.h
│   ├── display_task.h
│   └── serial_task.h
├── python_logger/
│   └── can_logger.py
└── README.md

---

## Skills Demonstrated

- Embedded C++ firmware with FreeRTOS (tasks, queues, mutexes)
- SPI peripheral driver integration (MCP2515)
- CAN bus protocol implementation
- Automotive cybersecurity — IDS with 3 attack vectors
- Real-time OLED display with mutex-safe rendering
- Python serial data capture pipeline