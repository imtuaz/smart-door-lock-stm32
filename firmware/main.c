/*
 * main.c - Smart door lock: STM32F103C8T6 + RC522 + keypad + LCD + servo
 *          + ESP8266 (Gmail alerts).
 *
 * The main loop never blocks:
 *   1. read inputs   (keypad every loop, RFID every 100 ms)
 *   2. let the door state machine react            (door_lock.c)
 *   3. copy its outputs to the hardware            (LCD, servo, LED, ESP)
 */
#include <string.h>
#include "stm32f10x.h"
#include "board.h"
#include "config.h"
#include "timebase.h"
#include "keypad.h"
#include "rc522.h"
#include "lcd_i2c.h"
#include "servo.h"
#include "alert.h"
#include "door_lock.h"
#include "card_store.h"
#include "settings.h"

#define RFID_PERIOD_MS   100     /* poll the reader 10 times per second   */
#define SAME_CARD_MS     2000    /* ignore the same card again for 2 s    */
#define BLINK_MS         300     /* LED toggles every 300 ms              */

static door_t s_door;

static void led_init(void)
{
    GPIO_InitTypeDef g;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    g.GPIO_Pin   = LED_PIN;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    g.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(LED_PORT, &g);
    GPIO_SetBits(LED_PORT, LED_PIN);          /* PC13 LED is active low: off */
}

static void led_set(int on)
{
    if (on)
        GPIO_ResetBits(LED_PORT, LED_PIN);
    else
        GPIO_SetBits(LED_PORT, LED_PIN);
}

int main(void)
{
    uint8_t  uid[UID_LEN], last_uid[UID_LEN] = { 0 };
    uint32_t last_rfid = 0, last_card_time = 0, servo_closed_at = 0, last_blink = 0;
    uint8_t  servo_is_open = 0, servo_holding = 0, led_on = 0;

    /* ---------- start-up ---------- */
    timebase_init();
    led_init();
    alert_init();
    keypad_init();
    servo_init();
    rc522_init();
    if (lcd_init() != 0)
        led_set(1);                           /* LCD missing: LED stays on */

    servo_write_us(SERVO_CLOSE_US);           /* make sure the door is locked */
    delay_ms(SERVO_RELEASE_MS);
    servo_release();

    card_store_load();
    door_init(&s_door, settings_load_pin(), millis());

    /* ---------- main loop ---------- */
    for (;;) {
        uint32_t now = millis();

        /* 1. inputs */
        char key = keypad_poll(now);
        if (key)
            door_key(&s_door, key, now);

        if ((uint32_t)(now - last_rfid) >= RFID_PERIOD_MS) {
            last_rfid = now;
            if (rc522_read_uid(uid)) {
                /* a card lying on the reader must not trigger again and again */
                int same = memcmp(uid, last_uid, UID_LEN) == 0
                           && (uint32_t)(now - last_card_time) < SAME_CARD_MS;
                last_card_time = now;
                if (!same) {
                    memcpy(last_uid, uid, UID_LEN);
                    door_card(&s_door, uid, now);
                }
            }
        }

        /* 2. state machine timing */
        door_tick(&s_door, now);

        /* 3. outputs */
        if (s_door.lcd_dirty) {
            lcd_show(s_door.lcd[0], s_door.lcd[1]);
            s_door.lcd_dirty = 0;
        }

        if (s_door.door_open && !servo_is_open) {
            servo_write_us(SERVO_OPEN_US);
            servo_is_open = 1;
            servo_holding = 1;
        } else if (!s_door.door_open && servo_is_open) {
            servo_write_us(SERVO_CLOSE_US);
            servo_is_open = 0;
            servo_closed_at = now;
        }
        /* after closing, stop the pulse so the servo does not buzz */
        if (servo_holding && !servo_is_open
            && (uint32_t)(now - servo_closed_at) >= SERVO_RELEASE_MS) {
            servo_release();
            servo_holding = 0;
        }

        if (s_door.alert_intruder) {
            alert_send(ALERT_INTRUDER, now);
            s_door.alert_intruder = 0;
        }
        if (s_door.alert_panic) {
            alert_send(ALERT_PANIC, now);
            s_door.alert_panic = 0;
        }
        alert_update(now);

        if (s_door.blink) {
            if ((uint32_t)(now - last_blink) >= BLINK_MS) {
                last_blink = now;
                led_on = !led_on;
                led_set(led_on);
            }
        } else if (led_on) {
            led_on = 0;
            led_set(0);
        }
    }
}
