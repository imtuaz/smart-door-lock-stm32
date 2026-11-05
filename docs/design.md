# Design notes

## Card storage in flash

STM32F103C8 has 64 KB of flash in **1 KB pages**. Cards and the PIN live in the
last 3 pages, at the end of flash, so they never overlap the program:

| Address | Content |
|---------|---------|
| `0x0800F000` | card list, page A |
| `0x0800F400` | card list, page B |
| `0x0800F800` | PIN (with `~PIN` integrity check) |

Each card page holds a header `{magic, sequence, count}` and up to 50 records of
8 bytes (5 UID bytes + 3 padding, keeping 16-bit alignment for half-word writes).

A save always writes to the page **not** in use and writes the header **last**.
If power fails during a save, the new page has no valid header and the old page,
still complete, is used at the next boot. The valid page with the higher sequence
number is the current one; pages alternate, which also spreads flash wear.

## Non-blocking main loop

`millis()` comes from SysTick (1 ms). The door state machine compares times
instead of waiting, so the keypad and RFID are read continuously, also during the
10 s door countdown and the lockout.

## Security behaviour

- PIN digits are shown as `*`.
- More than 3 wrong attempts (wrong PIN or unknown card) lock the keypad for
  5 s, then 10 s, 15 s … up to 60 s, and an intruder email is sent
  (on the 4th miss, then every 3 more).
- The **panic PIN** opens the door with exactly the same screen as the normal
  PIN; only the ESP8266 receives the silent alert. It cannot be chosen as the
  user PIN.
- A half-typed PIN is cleared after 15 s; admin mode exits after 30 s.
- `REQUIRE_CARD_AND_PIN 1` in `config.h` switches to two-factor mode
  (valid card, then PIN).

## STM32 ↔ ESP8266 link

Two lines, idle HIGH, pulled LOW for 1.5 s to raise an alert:
PB0 → D7 (intruder) and PB1 → D5 (panic). The ESP8266 uses `INPUT_PULLUP` so an
unplugged STM32 never triggers a false alarm, and limits each alert type to one
email per 30 s.

## Credentials

Wi-Fi and Gmail credentials are kept in `esp8266/door_alert/secrets.h`, which is
git-ignored. `secrets.example.h` shows the format. The Gmail password is an
**app password**, not the account password.

## Testability

All decisions (PIN, cards, lockout, admin mode, PIN change) are in
`firmware/app/`, which has no hardware calls. Flash access goes through
`flash_port.h`; on the PC it is replaced by a NOR-flash simulator that enforces
erase-to-0xFF, 1→0-only writes and 16-bit alignment, and can simulate a power
cut after N writes.
