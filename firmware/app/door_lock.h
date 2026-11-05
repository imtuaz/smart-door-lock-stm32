/*
 * door_lock.h - the brain of the door lock (hardware independent).
 *
 * It is a state machine driven by 3 kinds of input:
 *     door_key()   a key was pressed ('0'..'9', '*' = MODE, '#' = CLEAR)
 *     door_card()  a card UID was read
 *     door_tick()  called often (every loop) with the current time in ms
 *
 * It never waits (no Delay_Ms inside), so the keypad and RFID keep being
 * read while the door is open or a message is shown. The results are put
 * in the "outputs" part of door_t; main.c copies them to the hardware:
 *     lcd[2][17] + lcd_dirty  -> LCD
 *     door_open               -> servo
 *     alert_intruder/panic    -> pulse to ESP8266 (main clears the flag)
 *     blink                   -> LED PC13
 */
#ifndef DOOR_LOCK_H
#define DOOR_LOCK_H

#include <stdint.h>
#include "config.h"

#define KEY_MODE  '*'
#define KEY_CLEAR '#'

typedef enum {
    ST_IDLE,          /* welcome screen                         */
    ST_PIN,           /* typing the PIN                         */
    ST_MESSAGE,       /* showing a result for a short time      */
    ST_DOOR_OPEN,     /* servo open, counting down              */
    ST_LOCKOUT,       /* too many wrong attempts, input ignored */
    ST_ADMIN_ADD,     /* master card: waiting for a card to add */
    ST_ADMIN_REMOVE,  /* waiting for a card to remove           */
    ST_CHG_OLD,       /* change PIN: type current PIN           */
    ST_CHG_NEW,       /* change PIN: type new PIN               */
    ST_CHG_CONFIRM    /* change PIN: type new PIN again         */
} door_state_t;

typedef struct {
    /* ---- internal state ---- */
    door_state_t state;
    door_state_t after_msg;     /* where to go when the message ends      */
    uint32_t     until_ms;      /* end of message / door open / lockout   */
    uint32_t     last_input_ms; /* for timeouts while typing / in admin   */
    uint16_t     pin;           /* current user PIN                       */
    uint16_t     entry;         /* digits typed so far, as a number       */
    uint8_t      digits;        /* how many digits typed                  */
    uint16_t     new_pin;       /* change PIN: first entry                */
    uint8_t      wrong;         /* wrong attempts in a row                */
    int32_t      shown_sec;     /* countdown value currently on the LCD   */
    uint8_t      card_ok;       /* REQUIRE_CARD_AND_PIN: card was valid   */

    /* ---- outputs, read by main.c ---- */
    char         lcd[2][17];
    uint8_t      lcd_dirty;
    uint8_t      door_open;
    uint8_t      alert_intruder;
    uint8_t      alert_panic;
    uint8_t      blink;
} door_t;

void door_init(door_t *d, uint16_t pin, uint32_t now);
void door_key(door_t *d, char key, uint32_t now);
void door_card(door_t *d, const uint8_t uid[UID_LEN], uint32_t now);
void door_tick(door_t *d, uint32_t now);

#endif /* DOOR_LOCK_H */
