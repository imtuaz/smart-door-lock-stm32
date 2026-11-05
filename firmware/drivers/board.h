/*
 * board.h - pin assignment (STM32F103C8T6 "Blue Pill").
 *
 *  Device        Pin          Notes
 *  ------------  -----------  ----------------------------------------
 *  Keypad rows   PA0..PA3     input pull-up
 *  Keypad cols   PA4..PA6     output push-pull
 *  RC522 SDA/CS  PB12         SPI2, software chip select
 *  RC522 SCK     PB13         SPI2
 *  RC522 MISO    PB14         SPI2
 *  RC522 MOSI    PB15         SPI2
 *  RC522 RST     PA8          high = running
 *  LCD SCL       PB6          I2C1, PCF8574 backpack
 *  LCD SDA       PB7          I2C1
 *  Servo         PB9          TIM4 channel 4, 50 Hz
 *  LED           PC13         on-board LED, active low
 *  ESP intruder  PB0  -> ESP8266 D7 (GPIO13), active low
 *  ESP panic     PB1  -> ESP8266 D5 (GPIO14), active low
 *
 *  Power: RC522 and LCD backpack 3.3 V/5 V as per module, servo from 5 V
 *  (not from the Blue Pill 3.3 V pin). All GNDs connected together.
 */
#ifndef BOARD_H
#define BOARD_H

#include "stm32f10x.h"

#define KP_PORT        GPIOA
#define KP_ROW_PINS    (GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_3)
#define KP_COL_PINS    (GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6)

#define RC522_CS_PORT  GPIOB
#define RC522_CS_PIN   GPIO_Pin_12
#define RC522_RST_PORT GPIOA
#define RC522_RST_PIN  GPIO_Pin_8

#define LCD_I2C        I2C1
#define LCD_I2C_ADDR   0x27      /* PCF8574 (0x3F on PCF8574A boards) */

#define LED_PORT       GPIOC
#define LED_PIN        GPIO_Pin_13

#define ALERT_PORT     GPIOB
#define ALERT_PIN_INTRUDER GPIO_Pin_0
#define ALERT_PIN_PANIC    GPIO_Pin_1

#endif /* BOARD_H */
