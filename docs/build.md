# Build and flash

## 1. STM32 firmware (Keil µVision 5 + Standard Peripheral Library)

1. Download **STM32F10x_StdPeriph_Lib_V3.5.0** from st.com (search "STSW-STM32054").
2. Keil: *Project → New µVision Project*, device **STM32F103C8**.
   When asked for run-time components, cancel (we add SPL by hand).
3. Add these files from the SPL package to a group `SPL`:
   - `Libraries/CMSIS/CM3/DeviceSupport/ST/STM32F10x/startup/arm/startup_stm32f10x_md.s`
   - `Libraries/CMSIS/CM3/DeviceSupport/ST/STM32F10x/system_stm32f10x.c`
   - `Libraries/STM32F10x_StdPeriph_Driver/src/`: `stm32f10x_gpio.c`, `stm32f10x_rcc.c`,
     `stm32f10x_spi.c`, `stm32f10x_i2c.c`, `stm32f10x_tim.c`, `misc.c`
   - copy `Project/STM32F10x_StdPeriph_Template/stm32f10x_conf.h` into `firmware/`
4. Add `firmware/main.c`, all `firmware/app/*.c` and `firmware/drivers/*.c`.
5. *Options for Target*:
   - **C/C++** → Define: `USE_STDPERIPH_DRIVER, STM32F10X_MD`
   - **C/C++** → tick **C99 Mode** (ARM Compiler 5) or use ARM Compiler 6
   - **C/C++** → Include Paths: `firmware`, `firmware/app`, `firmware/drivers`,
     SPL `inc` folder, CMSIS `CM3/CoreSupport`, `CM3/DeviceSupport/ST/STM32F10x`
   - **Debug** → ST-Link Debugger, **Settings → Flash Download** → tick *Reset and Run*
6. Build (F7), connect ST-Link (SWDIO, SWCLK, GND, 3.3V), Download (F8).

`system_stm32f10x.c` sets the clock to 72 MHz from the 8 MHz crystal, which the
timing in the code assumes (SysTick 1 ms, TIM4 1 MHz, SPI2 4.5 MHz).

### STM32CubeIDE instead of Keil
Create an empty C project for STM32F103C8, delete the generated HAL files, and add
the same SPL files (use the `startup/gcc_ride7/startup_stm32f10x_md.s` startup).
Same defines and include paths.

## 2. ESP8266 (Arduino IDE)

1. *File → Preferences → Additional boards URL*:
   `http://arduino.esp8266.com/stable/package_esp8266com_index.json`,
   then *Boards Manager* → install **esp8266**. Board: **NodeMCU 1.0 (ESP-12E)**.
2. *Library Manager* → install **ESP Mail Client** (Mobizt), version 3.x.
3. Copy `esp8266/door_alert/secrets.example.h` to `secrets.h` and fill in Wi-Fi,
   sender Gmail, **app password** and recipient.
4. Open `door_alert.ino`, upload, open Serial Monitor at 115200.

Test without the STM32: connect D7 to GND for a moment → an intruder mail is sent.

## 3. PC tests (no hardware)

```bash
make test             # 140 checks of the door logic with a simulated flash
make check-firmware   # compile every firmware file against an SPL stub header
```
