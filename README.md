## Demo

[![Smart door lock demo](https://img.youtube.com/vi/KqCW7kBANcY/0.jpg)](https://www.youtube.com/watch?v=KqCW7kBANcY)

# Smart Door Lock — STM32F103 + RFID + Keypad + ESP8266

*Khóa cửa tự động thông minh — đồ án môn Vi điều khiển, HCMUS (2025).*

An access-control door lock built around an **STM32F103C8T6**:
open with an **RFID card (RC522)** or a **4-digit PIN (3x4 keypad)**, a **servo**
drives the latch, a **16x2 I2C LCD** guides the user, and an **ESP8266** sends
**Gmail alerts** on break-in attempts or when the **panic PIN** is entered.


## Features

- **RFID**: up to 50 user cards, stored in flash (survives power loss)
- **Master card**: scan once → add cards, twice → remove cards, three times → exit
- **PIN**: 4 digits, hidden as `****`, changeable from the keypad (`*` → old → new → confirm), saved in flash
- **Panic PIN** (`5005`): opens the door exactly like the normal PIN, but silently emails the owner
- **Brute-force protection**: more than 3 wrong PINs/unknown cards → keypad locked 5 s, 10 s, 15 s… (max 60 s) and an intruder email
- **Auto-close** after 10 s with countdown on the LCD (`#` closes immediately)
- Non-blocking firmware: keypad and RFID stay responsive during countdowns
- **Power-cut-safe flash storage** (two pages, header written last)

## Hardware

| Part | Notes |
|------|-------|
| STM32F103C8T6 "Blue Pill" | 72 MHz Cortex-M3, ST-Link for flashing |
| RC522 RFID module | SPI2, 13.56 MHz MIFARE cards/tags |
| 3x4 membrane keypad | matrix, 7 wires |
| LCD 1602 + PCF8574 I2C backpack | address 0x27 (0x3F on some boards) |
| SG90 servo | powered from 5 V |
| NodeMCU ESP8266 (CP2102) | Wi-Fi, sends Gmail via SMTP |

### Wiring

| Device | Signal | STM32 pin |
|--------|--------|-----------|
| Keypad | rows 1-4 | PA0 – PA3 (input pull-up) |
| Keypad | cols 1-3 | PA4 – PA6 (output) |
| RC522 | SDA (CS) / SCK / MISO / MOSI | PB12 / PB13 / PB14 / PB15 |
| RC522 | RST | PA8 |
| LCD I2C | SCL / SDA | PB6 / PB7 |
| Servo | signal | PB9 (TIM4_CH4) |
| ESP8266 | D7 ← intruder alert | PB0 |
| ESP8266 | D5 ← panic alert | PB1 |
| LED | on-board | PC13 |

All grounds connected together. Full pin table: [firmware/drivers/board.h](firmware/drivers/board.h).

```mermaid
flowchart LR
    KP[Keypad 3x4] -->|GPIO| MCU[STM32F103C8T6]
    RF[RC522 RFID] <-->|SPI2| MCU
    MCU -->|I2C1| LCD[LCD 16x2]
    MCU -->|PWM TIM4| SV[Servo]
    MCU -->|PB0 / PB1| ESP[ESP8266]
    ESP -->|Wi-Fi SMTP| GM[Gmail]
```

## How to use

| Action | Keys / card |
|--------|-------------|
| Open with PIN | type 4 digits (default `1234`) |
| Correct a typo | `#` |
| Close the door early | `#` while open |
| Change PIN | `*` → current PIN → new PIN → new PIN again |
| Open with card | hold a registered card on the reader |
| Add cards | scan master card → scan new cards |
| Remove cards | scan master card twice → scan cards to remove |
| Leave admin mode | scan master a third time, or `#` |

## Software architecture

```
firmware/
  app/           hardware-independent logic (tested on PC)
    door_lock.c    state machine: PIN, cards, lockout, panic, admin, change PIN
    card_store.c   card list in RAM + double-buffered flash pages
    settings.c     PIN in flash with integrity check
    config.h       every constant in one place
  drivers/       STM32 Standard Peripheral Library drivers
    keypad.c  rc522.c  lcd_i2c.c  servo.c  flash_f1.c  timebase.c  alert.c
  main.c         loop: read inputs → door_lock → write outputs
esp8266/door_alert/   Arduino sketch, Gmail via ESP Mail Client
tests/                PC unit tests, NOR-flash simulator, SPL stub header
docs/                 build guide, design notes
```

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> PIN: digit
    PIN --> DOOR_OPEN: correct / panic PIN
    PIN --> MESSAGE: wrong PIN (≤3)
    PIN --> LOCKOUT: wrong PIN (>3) + email
    IDLE --> DOOR_OPEN: valid card
    IDLE --> ADMIN_ADD: master card
    ADMIN_ADD --> ADMIN_REMOVE: master card
    ADMIN_REMOVE --> IDLE: master card / #
    IDLE --> CHANGE_PIN: *
    CHANGE_PIN --> IDLE: done / #
    DOOR_OPEN --> IDLE: after 10 s
    LOCKOUT --> IDLE: after 5 s × extra misses
    MESSAGE --> IDLE: after 1.5 s
```

The state machine never waits; `main.c` calls `door_key()`, `door_card()` and
`door_tick()` and copies the outputs (LCD text, servo, LED, alerts) to the
hardware. This is what makes it testable on a PC.

## Tests

```bash
make test             # 140 checks, AddressSanitizer + UBSan
make check-firmware   # all firmware files compile against the SPL interface
```

Covered: PIN open/close timing, clear key, panic PIN (silent, same screen),
lockout growth and cap, alert on 4th and 7th miss, unknown cards, master
add/remove/exit, admin timeout, change PIN and its error cases, PIN timeout,
inputs ignored while open, `millis()` wrap-around after 49 days, LCD line length,
flash persistence, 50-card capacity, **power cut during a save**, and page
alternation. A mutation check (injecting 4 deliberate bugs) confirmed each one
makes the tests fail.

Build and flash: [docs/build.md](docs/build.md) · Design details: [docs/design.md](docs/design.md)

## Team

Hồ Anh Tuấn · Đào Trần Hoàng Quân 
