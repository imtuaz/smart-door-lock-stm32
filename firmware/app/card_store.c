#include <string.h>
#include "card_store.h"
#include "flash_port.h"

#define STORE_MAGIC   0xCA5Du
#define HEADER_SIZE   8u
#define RECORD_SIZE   8u           /* 5 UID bytes + 3 padding: keeps 16-bit alignment */

/* The whole list must fit in one flash page */
typedef char check_page_fits[(HEADER_SIZE + MAX_SLAVE_CARDS * RECORD_SIZE
                              <= FLASH_PAGE_SIZE) ? 1 : -1];

static const uint8_t k_master[UID_LEN] = MASTER_UID;

static uint8_t  s_uid[MAX_SLAVE_CARDS][UID_LEN];   /* packed list, no holes */
static int      s_count;
static uint16_t s_seq;                             /* sequence of current page */
static uint32_t s_page;                            /* 0 = nothing saved yet    */

/* ------------------------------------------------------------ helpers -- */

static uint16_t get_u16(const uint8_t *p)
{
    return (uint16_t)(p[0] | (p[1] << 8));         /* little-endian, like the MCU */
}

static void put_u16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFF);
    p[1] = (uint8_t)(v >> 8);
}

/* Read a page header. Returns 1 if it is a valid, complete page. */
static int read_header(uint32_t page, uint16_t *seq, uint16_t *count)
{
    uint8_t h[HEADER_SIZE];
    flash_read(page, h, HEADER_SIZE);
    *seq   = get_u16(&h[2]);
    *count = get_u16(&h[4]);
    return get_u16(&h[0]) == STORE_MAGIC && *count <= MAX_SLAVE_CARDS;
}

/* "a is newer than b", also correct when the 16-bit counter wraps around */
static int seq_newer(uint16_t a, uint16_t b)
{
    return (int16_t)(a - b) > 0;
}

static int find(const uint8_t uid[UID_LEN])
{
    for (int i = 0; i < s_count; i++)
        if (memcmp(s_uid[i], uid, UID_LEN) == 0)
            return i;
    return -1;
}

/* Write the RAM list to the page that is NOT in use, header last */
static void save(void)
{
    uint32_t target = (s_page == FLASH_CARDS_A) ? FLASH_CARDS_B : FLASH_CARDS_A;
    uint16_t seq    = (uint16_t)(s_seq + 1);
    uint8_t  rec[RECORD_SIZE];
    uint8_t  h[HEADER_SIZE];

    flash_erase_page(target);

    for (int i = 0; i < s_count; i++) {
        memset(rec, 0xFF, sizeof rec);
        memcpy(rec, s_uid[i], UID_LEN);
        flash_write(target + HEADER_SIZE + (uint32_t)i * RECORD_SIZE, rec, RECORD_SIZE);
    }

    /* Commit: only now the new page becomes valid */
    put_u16(&h[0], STORE_MAGIC);
    put_u16(&h[2], seq);
    put_u16(&h[4], (uint16_t)s_count);
    put_u16(&h[6], 0xFFFF);
    flash_write(target, h, HEADER_SIZE);

    s_page = target;
    s_seq  = seq;
}

/* ---------------------------------------------------------------- API -- */

void card_store_load(void)
{
    uint16_t seq_a, cnt_a, seq_b, cnt_b;
    int ok_a = read_header(FLASH_CARDS_A, &seq_a, &cnt_a);
    int ok_b = read_header(FLASH_CARDS_B, &seq_b, &cnt_b);
    uint16_t count = 0;

    s_count = 0;
    s_seq   = 0;
    s_page  = 0;

    if (ok_a && (!ok_b || seq_newer(seq_a, seq_b))) {
        s_page = FLASH_CARDS_A; s_seq = seq_a; count = cnt_a;
    } else if (ok_b) {
        s_page = FLASH_CARDS_B; s_seq = seq_b; count = cnt_b;
    }

    for (uint16_t i = 0; i < count; i++) {
        uint8_t rec[RECORD_SIZE];
        flash_read(s_page + HEADER_SIZE + (uint32_t)i * RECORD_SIZE, rec, RECORD_SIZE);
        memcpy(s_uid[s_count++], rec, UID_LEN);
    }
}

card_kind_t card_store_check(const uint8_t uid[UID_LEN])
{
    if (memcmp(uid, k_master, UID_LEN) == 0)
        return CARD_MASTER;
    return (find(uid) >= 0) ? CARD_SLAVE : CARD_UNKNOWN;
}

store_result_t card_store_add(const uint8_t uid[UID_LEN])
{
    if (memcmp(uid, k_master, UID_LEN) == 0)
        return STORE_IS_MASTER;
    if (find(uid) >= 0)
        return STORE_EXISTS;
    if (s_count >= MAX_SLAVE_CARDS)
        return STORE_FULL;
    memcpy(s_uid[s_count++], uid, UID_LEN);
    save();
    return STORE_OK;
}

store_result_t card_store_remove(const uint8_t uid[UID_LEN])
{
    if (memcmp(uid, k_master, UID_LEN) == 0)
        return STORE_IS_MASTER;
    int i = find(uid);
    if (i < 0)
        return STORE_NOT_FOUND;
    /* close the gap so the list stays packed */
    for (; i < s_count - 1; i++)
        memcpy(s_uid[i], s_uid[i + 1], UID_LEN);
    s_count--;
    save();
    return STORE_OK;
}

int card_store_count(void)
{
    return s_count;
}

void card_store_clear_all(void)
{
    s_count = 0;
    save();
}
