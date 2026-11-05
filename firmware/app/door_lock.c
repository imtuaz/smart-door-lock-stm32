#include <stdio.h>
#include <string.h>
#include "door_lock.h"
#include "card_store.h"
#include "settings.h"

#define ADMIN_TIMEOUT_MS 30000   /* leave admin mode if nothing happens */

/* =============================================================== helpers */

/* Time comparison that still works when the ms counter wraps (49 days) */
static int time_reached(uint32_t now, uint32_t t)
{
    return (int32_t)(now - t) >= 0;
}

static void lcd_set(door_t *d, const char *l0, const char *l1)
{
    snprintf(d->lcd[0], sizeof d->lcd[0], "%s", l0);
    snprintf(d->lcd[1], sizeof d->lcd[1], "%s", l1);
    d->lcd_dirty = 1;
}

static void clear_entry(door_t *d)
{
    d->entry  = 0;
    d->digits = 0;
}

/* Line 2 while typing: one '*' per digit (never show the real digits) */
static void show_stars(door_t *d)
{
    char stars[PIN_DIGITS + 1];
    memset(stars, '*', d->digits);
    stars[d->digits] = '\0';
    snprintf(d->lcd[1], sizeof d->lcd[1], "%s", stars);
    d->lcd_dirty = 1;
}

/* Enter a state and draw its screen */
static void enter(door_t *d, door_state_t st, uint32_t now)
{
    d->state = st;
    d->last_input_ms = now;
    d->shown_sec = -1;
    d->blink = 0;
    clear_entry(d);

    switch (st) {
    case ST_IDLE:
        d->card_ok = 0;
        lcd_set(d, "   Xin chao!", "Nhap MK/quet the");
        break;
    case ST_PIN:          lcd_set(d, "Nhap mat khau:", ""); break;
    case ST_ADMIN_ADD:    lcd_set(d, "Them the", "Quet the...");  break;
    case ST_ADMIN_REMOVE: lcd_set(d, "Xoa the", "Quet the...");   break;
    case ST_CHG_OLD:      lcd_set(d, "Doi MK: MK cu", ""); break;
    case ST_CHG_NEW:      lcd_set(d, "Doi MK: MK moi", ""); break;
    case ST_CHG_CONFIRM:  lcd_set(d, "Nhap lai MK moi", ""); break;
    default: break;       /* MESSAGE, DOOR_OPEN, LOCKOUT draw themselves */
    }
}

/* Show 2 lines for MSG_SHORT_MS, then go to state `next` */
static void message(door_t *d, const char *l0, const char *l1,
                    door_state_t next, uint32_t now)
{
    enter(d, ST_MESSAGE, now);
    lcd_set(d, l0, l1);
    d->after_msg = next;
    d->until_ms = now + MSG_SHORT_MS;
}

static void open_door(door_t *d, uint32_t now)
{
    d->wrong = 0;
    enter(d, ST_DOOR_OPEN, now);
    d->door_open = 1;
    d->blink = 1;
    d->until_ms = now + DOOR_OPEN_MS;
    lcd_set(d, "Chinh xac!", "Moi vao");
}

/* A wrong PIN or an unknown card */
static void wrong_attempt(door_t *d, const char *what, uint32_t now)
{
    char line[17];
    d->wrong++;

    if (d->wrong > MAX_WRONG_ATTEMPTS) {
        /* Alert on the 4th miss, then on every 3 more (7th, 10th, ...) */
        if ((d->wrong - MAX_WRONG_ATTEMPTS - 1) % MAX_WRONG_ATTEMPTS == 0)
            d->alert_intruder = 1;

        uint32_t lock = (uint32_t)LOCKOUT_STEP_MS * (d->wrong - MAX_WRONG_ATTEMPTS);
        if (lock > LOCKOUT_MAX_MS)
            lock = LOCKOUT_MAX_MS;
        enter(d, ST_LOCKOUT, now);
        d->blink = 1;
        d->until_ms = now + lock;
        lcd_set(d, what, "");           /* countdown drawn by door_tick */
        return;
    }
    snprintf(line, sizeof line, "Con %d lan thu", MAX_WRONG_ATTEMPTS + 1 - d->wrong);
    message(d, what, line, ST_IDLE, now);
}

/* Add one digit. Returns 1 when PIN_DIGITS digits have been typed. */
static int add_digit(door_t *d, char key, uint32_t now)
{
    d->entry = (uint16_t)(d->entry * 10 + (key - '0'));
    d->digits++;
    d->last_input_ms = now;
    show_stars(d);
    return d->digits == PIN_DIGITS;
}

static void check_pin(door_t *d, uint16_t value, uint32_t now)
{
    if (REQUIRE_CARD_AND_PIN && !d->card_ok) {
        message(d, "Quet the truoc", "roi nhap MK", ST_IDLE, now);
        return;
    }
    if (value == PANIC_PIN) {
        /* Looks exactly like a normal opening: the attacker must not
         * notice. Only the ESP8266 gets the silent alert. */
        d->alert_panic = 1;
        open_door(d, now);
    } else if (value == d->pin) {
        open_door(d, now);
    } else {
        wrong_attempt(d, "Sai mat khau", now);
    }
}

static void draw_countdown(door_t *d, uint32_t now, const char *l0, const char *fmt)
{
    int32_t sec = (int32_t)((d->until_ms - now + 999) / 1000);
    if (sec != d->shown_sec) {
        char line[17];
        d->shown_sec = sec;
        snprintf(line, sizeof line, fmt, (int)sec);
        lcd_set(d, l0, line);
    }
}

/* ================================================================== API */

void door_init(door_t *d, uint16_t pin, uint32_t now)
{
    memset(d, 0, sizeof *d);
    d->pin = pin;
    enter(d, ST_IDLE, now);
}

void door_key(door_t *d, char key, uint32_t now)
{
    int is_digit = (key >= '0' && key <= '9');

    switch (d->state) {
    case ST_IDLE:
        if (is_digit) {
            enter(d, ST_PIN, now);
            add_digit(d, key, now);
        } else if (key == KEY_MODE) {
            enter(d, ST_CHG_OLD, now);
        }
        break;

    case ST_PIN:
        if (key == KEY_CLEAR) {
            if (d->digits == 0)
                enter(d, ST_IDLE, now);
            else {
                clear_entry(d);
                show_stars(d);
            }
        } else if (is_digit && add_digit(d, key, now)) {
            check_pin(d, d->entry, now);
        }
        break;

    case ST_CHG_OLD:
    case ST_CHG_NEW:
    case ST_CHG_CONFIRM:
        if (key == KEY_CLEAR) {
            message(d, "Da huy doi MK", "", ST_IDLE, now);
        } else if (is_digit && add_digit(d, key, now)) {
            uint16_t v = d->entry;
            if (d->state == ST_CHG_OLD) {
                if (v == d->pin) {
                    d->wrong = 0;
                    enter(d, ST_CHG_NEW, now);
                } else {
                    wrong_attempt(d, "Sai MK cu", now);   /* counts as attempt */
                }
            } else if (d->state == ST_CHG_NEW) {
                if (v == PANIC_PIN) {
                    message(d, "MK nay khong", "duoc phep dung", ST_IDLE, now);
                } else {
                    d->new_pin = v;
                    enter(d, ST_CHG_CONFIRM, now);
                }
            } else {
                if (v == d->new_pin) {
                    d->pin = v;
                    settings_save_pin(v);
                    message(d, "Doi MK", "thanh cong!", ST_IDLE, now);
                } else {
                    message(d, "MK khong khop", "Thu lai", ST_IDLE, now);
                }
            }
        }
        break;

    case ST_ADMIN_ADD:
    case ST_ADMIN_REMOVE:
        if (key == KEY_CLEAR)
            message(d, "Thoat cai dat", "", ST_IDLE, now);
        break;

    case ST_DOOR_OPEN:
        if (key == KEY_CLEAR)         /* close now instead of waiting */
            d->until_ms = now;
        break;

    case ST_MESSAGE:
    case ST_LOCKOUT:
        break;                        /* keys ignored */
    }
}

void door_card(door_t *d, const uint8_t uid[UID_LEN], uint32_t now)
{
    card_kind_t kind = card_store_check(uid);
    store_result_t r;

    switch (d->state) {
    case ST_IDLE:
    case ST_PIN:
        if (kind == CARD_MASTER) {
            enter(d, ST_ADMIN_ADD, now);
        } else if (kind == CARD_SLAVE) {
            if (REQUIRE_CARD_AND_PIN) {
                enter(d, ST_PIN, now);
                d->card_ok = 1;
                lcd_set(d, "The hop le", "Nhap mat khau:");
            } else {
                open_door(d, now);
            }
        } else {
            wrong_attempt(d, "The khong hop le", now);
        }
        break;

    case ST_ADMIN_ADD:
        if (kind == CARD_MASTER) {    /* master again: switch to remove mode */
            enter(d, ST_ADMIN_REMOVE, now);
            break;
        }
        r = card_store_add(uid);
        message(d, "Them the",
                r == STORE_OK ? "Thanh cong!" :
                r == STORE_EXISTS ? "The da co" : "Bo nho day!",
                ST_ADMIN_ADD, now);
        break;

    case ST_ADMIN_REMOVE:
        if (kind == CARD_MASTER) {    /* master a 3rd time: leave admin mode */
            message(d, "Thoat cai dat", "", ST_IDLE, now);
            break;
        }
        r = card_store_remove(uid);
        message(d, "Xoa the",
                r == STORE_OK ? "Thanh cong!" : "The chua them",
                ST_ADMIN_REMOVE, now);
        break;

    default:
        break;                        /* ignored while open / message / lockout */
    }
}

void door_tick(door_t *d, uint32_t now)
{
    switch (d->state) {
    case ST_MESSAGE:
        if (time_reached(now, d->until_ms))
            enter(d, d->after_msg, now);
        break;

    case ST_DOOR_OPEN:
        if (time_reached(now, d->until_ms)) {
            d->door_open = 0;
            enter(d, ST_IDLE, now);
        } else if (time_reached(now, d->last_input_ms + MSG_SHORT_MS)) {
            /* after "Chinh xac!" has been visible a moment, show countdown */
            draw_countdown(d, now, "Cua se dong", "trong vong %ds");
        }
        break;

    case ST_LOCKOUT:
        if (time_reached(now, d->until_ms))
            enter(d, ST_IDLE, now);
        else if (time_reached(now, d->last_input_ms + MSG_SHORT_MS))
            draw_countdown(d, now, "Tam khoa!", "Thu lai sau %ds");
        break;

    case ST_PIN:
    case ST_CHG_OLD:
    case ST_CHG_NEW:
    case ST_CHG_CONFIRM:
        if (time_reached(now, d->last_input_ms + PIN_TIMEOUT_MS))
            enter(d, ST_IDLE, now);   /* forgotten half-typed PIN */
        break;

    case ST_ADMIN_ADD:
    case ST_ADMIN_REMOVE:
        if (time_reached(now, d->last_input_ms + ADMIN_TIMEOUT_MS))
            enter(d, ST_IDLE, now);   /* never stay in admin mode unattended */
        break;

    case ST_IDLE:
        break;
    }
}
