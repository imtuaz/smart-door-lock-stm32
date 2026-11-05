/*
 * settings.h - the user PIN, stored in its own flash page.
 *
 * Page content: { magic 0x5E77, pin, ~pin, 0xFFFF }
 * ~pin (bitwise NOT) is a simple integrity check: if the page is erased
 * or half-written, pin and ~pin do not match and DEFAULT_PIN is used.
 */
#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdint.h>

uint16_t settings_load_pin(void);
void     settings_save_pin(uint16_t pin);

#endif /* SETTINGS_H */
