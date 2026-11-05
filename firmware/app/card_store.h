/*
 * card_store.h - list of authorised RFID cards, kept in RAM and flash.
 *
 * Flash layout (two pages, A and B, used alternately):
 *
 *   offset 0 : header  { magic 0xCA5D, sequence number, count, 0xFFFF }
 *   offset 8 : record 0 { uid[5], 3 padding bytes }   8 bytes each
 *   offset 16: record 1 ...
 *
 * Saving writes the whole list to the OTHER page and writes the header
 * last. If power is lost in the middle, the header of the new page is
 * missing, so on the next boot the old page (still complete) is used.
 * The valid page with the higher sequence number is the current one.
 */
#ifndef CARD_STORE_H
#define CARD_STORE_H

#include <stdint.h>
#include "config.h"

typedef enum {
    CARD_UNKNOWN = 0,
    CARD_SLAVE,
    CARD_MASTER
} card_kind_t;

typedef enum {
    STORE_OK = 0,
    STORE_EXISTS,      /* add: card already in the list   */
    STORE_FULL,        /* add: no free slot               */
    STORE_NOT_FOUND,   /* remove: card not in the list    */
    STORE_IS_MASTER    /* add/remove: master can't be a slave */
} store_result_t;

void           card_store_load(void);          /* call once at boot */
card_kind_t    card_store_check(const uint8_t uid[UID_LEN]);
store_result_t card_store_add(const uint8_t uid[UID_LEN]);
store_result_t card_store_remove(const uint8_t uid[UID_LEN]);
int            card_store_count(void);
void           card_store_clear_all(void);     /* factory reset */

#endif /* CARD_STORE_H */
