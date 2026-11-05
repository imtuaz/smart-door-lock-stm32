/*
 * config.h - all settings of the door lock in one place.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ------------------------------------------------------------ cards -- */
#define UID_LEN              5      /* 4 UID bytes + 1 check byte (BCC)          */
#define MAX_SLAVE_CARDS      50     /* user cards stored in flash                */

/* master card used to enter add/remove mode */
#define MASTER_UID           { 0x6C, 0x47, 0xDD, 0x41, 0xB7 }

/* --------------------------------------------------------- password -- */
#define PIN_DIGITS           4      /* 4-digit password                         */
#define DEFAULT_PIN          1234   /* factory PIN, change it from the keypad  */
#define PANIC_PIN            5005   /* panic PIN: opens + silent email alert    */

/* ---------------------------------------------------- door behaviour -- */
#define DOOR_OPEN_MS         10000  /* door closes after 10 s                   */
#define MSG_SHORT_MS         1500   /* how long result messages stay on LCD     */
#define MAX_WRONG_ATTEMPTS   3      /* more than 3 wrong -> lockout + alert     */
#define LOCKOUT_STEP_MS      5000   /* 5 s, growing with each extra miss        */
#define LOCKOUT_MAX_MS       60000  /* cap so the door is never locked forever  */
#define PIN_TIMEOUT_MS       15000  /* clear half-typed PIN after inactivity    */

/* 0 = card OR PIN opens the door (default)
 * 1 = two-factor: a valid card, then the PIN */
#define REQUIRE_CARD_AND_PIN 0

/* ------------------------------------------------------------ servo -- */
/* Servo pulse widths (TIM4 runs at 1 MHz, so values are in microseconds) */
#define SERVO_OPEN_US        2300
#define SERVO_CLOSE_US       1300
#define SERVO_RELEASE_MS     600    /* stop the pulse after closing: no jitter   */

/* ------------------------------------------------- ESP8266 alert link -- */
#define ALERT_PULSE_MS       1500   /* ESP polls with 1 s delays -> pulse > 1 s */

/* ------------------------------------------------------------ flash -- */
/* STM32F103C8: 64 KB flash, 1 KB pages. The last 3 pages hold the data,
 * at the end of flash so they never overlap the program. */
#define FLASH_PAGE_SIZE      1024u
#define FLASH_CARDS_A        0x0800F000u
#define FLASH_CARDS_B        0x0800F400u
#define FLASH_SETTINGS       0x0800F800u

#endif /* CONFIG_H */
