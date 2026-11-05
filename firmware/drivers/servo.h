/*
 * servo.h - SG90 servo on PB9 (TIM4 channel 4), 50 Hz PWM.
 *
 * Timer clock 72 MHz / 72 = 1 MHz -> 1 tick = 1 us
 * Period 20000 ticks = 20 ms (50 Hz). Pulse 1.0..2.0 ms sets the angle.
 * (The timer divides by PSC+1, so PSC = 71 gives exactly 1 MHz.)
 */
#ifndef SERVO_H
#define SERVO_H

#include <stdint.h>

void servo_init(void);
void servo_write_us(uint16_t pulse_us);
void servo_release(void);       /* no pulse: servo stops holding, no jitter */

#endif /* SERVO_H */
