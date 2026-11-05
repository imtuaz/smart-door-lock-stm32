#ifndef FAKE_FLASH_H
#define FAKE_FLASH_H

extern int fake_flash_errors;
extern int fake_flash_power_cut_after;
extern int fake_flash_erase_count;

void fake_flash_reset(void);

#endif /* FAKE_FLASH_H */
