#include "settings.h"
#include "flash_port.h"
#include "config.h"

#define SETTINGS_MAGIC 0x5E77u

uint16_t settings_load_pin(void)
{
    uint8_t b[8];
    flash_read(FLASH_SETTINGS, b, sizeof b);
    uint16_t magic = (uint16_t)(b[0] | (b[1] << 8));
    uint16_t pin   = (uint16_t)(b[2] | (b[3] << 8));
    uint16_t npin  = (uint16_t)(b[4] | (b[5] << 8));
    if (magic == SETTINGS_MAGIC && (uint16_t)~pin == npin && pin <= 9999)
        return pin;
    return DEFAULT_PIN;
}

void settings_save_pin(uint16_t pin)
{
    uint16_t npin = (uint16_t)~pin;
    uint8_t b[8] = {
        (uint8_t)(SETTINGS_MAGIC & 0xFF), (uint8_t)(SETTINGS_MAGIC >> 8),
        (uint8_t)(pin & 0xFF),            (uint8_t)(pin >> 8),
        (uint8_t)(npin & 0xFF),           (uint8_t)(npin >> 8),
        0xFF, 0xFF
    };
    flash_erase_page(FLASH_SETTINGS);
    flash_write(FLASH_SETTINGS, b, sizeof b);
}
