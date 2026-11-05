/*
 * flash_port.h - the 3 flash operations the application needs.
 *
 * On the STM32 they are implemented in drivers/flash_f1.c (registers).
 * In the PC tests they are implemented by tests/fake_flash.c, which
 * behaves like real NOR flash (erase -> 0xFF, writes can only clear bits,
 * 16-bit aligned). This lets us test card storage without a board.
 */
#ifndef FLASH_PORT_H
#define FLASH_PORT_H

#include <stdint.h>

void flash_erase_page(uint32_t addr);
/* len must be even, addr must be 2-byte aligned (STM32F1 writes half-words) */
void flash_write(uint32_t addr, const uint8_t *data, uint32_t len);
void flash_read(uint32_t addr, uint8_t *buf, uint32_t len);

#endif /* FLASH_PORT_H */
