/*
 * keypad.h - 3x4 matrix keypad (3 columns x 4 rows).
 *
 * Layout:
 *        col0 col1 col2
 *   row0   1    2    3
 *   row1   4    5    6
 *   row2   7    8    9
 *   row3   *    0    #        * = MODE, # = CLEAR
 */
#ifndef KEYPAD_H
#define KEYPAD_H

#include <stdint.h>

void keypad_init(void);
/* Call every loop. Returns the key ('0'-'9', '*', '#') once when it is
 * pressed (debounced), otherwise 0. */
char keypad_poll(uint32_t now_ms);

#endif /* KEYPAD_H */
