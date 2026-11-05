/*
 * fake_flash.c - NOR flash simulator for PC tests.
 *
 * Behaves like the STM32F1 flash:
 *   - erase sets a whole 1 KB page to 0xFF
 *   - a write can only change bits 1 -> 0 (writing 1 over 0 is an error)
 *   - writes are 16-bit: address and length must be even
 * It can also simulate a power cut: after `fake_flash_power_cut_after`
 * more half-word writes, all further writes are silently lost.
 */
#include <string.h>
#include <stdio.h>
#include "flash_port.h"
#include "config.h"
#include "fake_flash.h"

#define BASE  FLASH_CARDS_A
#define SIZE  (3 * FLASH_PAGE_SIZE)

static uint8_t mem[SIZE];
int fake_flash_errors;               /* rule violations seen     */
int fake_flash_power_cut_after = -1; /* -1 = never               */
int fake_flash_erase_count;

void fake_flash_reset(void)
{
    memset(mem, 0xFF, sizeof mem);
    fake_flash_errors = 0;
    fake_flash_power_cut_after = -1;
    fake_flash_erase_count = 0;
}

static int in_range(uint32_t addr, uint32_t len)
{
    if (addr < BASE || addr + len > BASE + SIZE) {
        printf("  fake_flash: access out of range 0x%08X len %u\n", addr, len);
        fake_flash_errors++;
        return 0;
    }
    return 1;
}

void flash_erase_page(uint32_t addr)
{
    if ((addr - BASE) % FLASH_PAGE_SIZE != 0) {
        fake_flash_errors++;
        return;
    }
    if (!in_range(addr, FLASH_PAGE_SIZE))
        return;
    if (fake_flash_power_cut_after == 0)
        return;
    memset(&mem[addr - BASE], 0xFF, FLASH_PAGE_SIZE);
    fake_flash_erase_count++;
}

void flash_write(uint32_t addr, const uint8_t *data, uint32_t len)
{
    if ((addr & 1u) || (len & 1u)) {
        printf("  fake_flash: unaligned write 0x%08X len %u\n", addr, len);
        fake_flash_errors++;
        return;
    }
    if (!in_range(addr, len))
        return;
    for (uint32_t i = 0; i < len; i += 2) {
        if (fake_flash_power_cut_after == 0)
            return;                          /* power is gone */
        if (fake_flash_power_cut_after > 0)
            fake_flash_power_cut_after--;
        for (uint32_t k = 0; k < 2; k++) {
            uint8_t *p = &mem[addr - BASE + i + k];
            if ((*p & data[i + k]) != data[i + k]) {
                printf("  fake_flash: writing 1 over 0 at 0x%08X\n", addr + i + k);
                fake_flash_errors++;
            }
            *p &= data[i + k];
        }
    }
}

void flash_read(uint32_t addr, uint8_t *buf, uint32_t len)
{
    if (!in_range(addr, len)) {
        memset(buf, 0xFF, len);
        return;
    }
    memcpy(buf, &mem[addr - BASE], len);
}
