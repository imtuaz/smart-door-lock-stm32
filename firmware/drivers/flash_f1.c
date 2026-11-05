/*
 * flash_f1.c - STM32F1 internal flash, implements app/flash_port.h.
 *
 * Unlock with the 2 keys, then page erase (PER) or program (PG):
 *   - the flash is locked again after each operation
 *   - error flags are cleared before starting
 *   - a write must be 16-bit aligned (checked)
 */
#include "stm32f10x.h"
#include "flash_port.h"

#define KEY1 0x45670123u
#define KEY2 0xCDEF89ABu

static void wait_ready(void)
{
    while (FLASH->SR & FLASH_SR_BSY) {
    }
}

static void unlock(void)
{
    if (FLASH->CR & FLASH_CR_LOCK) {
        FLASH->KEYR = KEY1;              /* both keys, in this order */
        FLASH->KEYR = KEY2;
    }
    FLASH->SR = FLASH_SR_EOP | FLASH_SR_PGERR | FLASH_SR_WRPRTERR;  /* clear flags */
}

static void lock(void)
{
    FLASH->CR |= FLASH_CR_LOCK;          /* protect against stray writes */
}

void flash_erase_page(uint32_t addr)
{
    wait_ready();
    unlock();
    FLASH->CR |= FLASH_CR_PER;           /* page erase mode   */
    FLASH->AR  = addr;                   /* which page        */
    FLASH->CR |= FLASH_CR_STRT;          /* go                */
    wait_ready();
    FLASH->CR &= ~FLASH_CR_PER;
    lock();
}

void flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if (data == 0 || len == 0 || (len & 1u) || (addr & 1u))
        return;                          /* F1 programs 16-bit half-words only */

    wait_ready();
    unlock();
    FLASH->CR |= FLASH_CR_PG;            /* programming mode  */
    for (uint32_t i = 0; i < len; i += 2) {
        /* build the half-word byte by byte: data may be unaligned */
        uint16_t hw = (uint16_t)(data[i] | (data[i + 1] << 8));
        *(volatile uint16_t *)(uintptr_t)(addr + i) = hw;
        wait_ready();
    }
    FLASH->CR &= ~FLASH_CR_PG;
    lock();
}

void flash_read(uint32_t addr, uint8_t *buf, uint32_t len)
{
    /* Flash is memory-mapped: reading is just reading memory */
    const volatile uint8_t *p = (const volatile uint8_t *)(uintptr_t)addr;
    for (uint32_t i = 0; i < len; i++)
        buf[i] = p[i];
}
