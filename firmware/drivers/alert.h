/*
 * alert.h - signal lines to the ESP8266, which sends the Gmail.
 *
 * Each line idles HIGH. To raise an alert the STM32 pulls it LOW for
 * ALERT_PULSE_MS; the ESP8266 sees the LOW level and sends the email.
 *   PB0 -> ESP D7 : intruder (more than 3 wrong attempts)
 *   PB1 -> ESP D5 : panic PIN entered (silent alert)
 * Both boards are 3.3 V, so they can be wired directly (common GND).
 */
#ifndef ALERT_H
#define ALERT_H

#include <stdint.h>

typedef enum { ALERT_INTRUDER = 0, ALERT_PANIC = 1 } alert_t;

void alert_init(void);
void alert_send(alert_t which, uint32_t now_ms);
void alert_update(uint32_t now_ms);    /* releases the line after the pulse */

#endif /* ALERT_H */
