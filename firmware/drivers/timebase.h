/*
 * timebase.h - millisecond clock from SysTick.
 * SysTick counts milliseconds and the application compares times instead
 * of waiting, so the keypad and RFID keep working during countdowns.
 */
#ifndef TIMEBASE_H
#define TIMEBASE_H

#include <stdint.h>

void     timebase_init(void);
uint32_t millis(void);
void     delay_ms(uint32_t ms);     /* only used during start-up */

#endif /* TIMEBASE_H */
