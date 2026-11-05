/*
 * rc522.h - MFRC522 RFID reader (13.56 MHz, MIFARE cards) over SPI2.
 *
 * Reading a card UID takes 2 commands sent through the reader:
 *   1. REQA (0x26)          "is there a card?"  -> card answers ATQA
 *   2. ANTICOLL (0x93 0x20) "send your UID"     -> 4 UID bytes + BCC
 * BCC = UID0 ^ UID1 ^ UID2 ^ UID3, used to check the reception.
 * After reading, the card is put to sleep with HALT so it is not read
 * again and again while it stays on the reader.
 */
#ifndef RC522_H
#define RC522_H

#include <stdint.h>

void    rc522_init(void);
uint8_t rc522_version(void);            /* 0x91 or 0x92 on a genuine chip */
/* Returns 1 and fills uid[5] if a (new) card is present, else 0 */
int     rc522_read_uid(uint8_t uid[5]);

#endif /* RC522_H */
