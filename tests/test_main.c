/*
 * test_main.c - PC tests of the door lock logic (no board needed).
 * Run with:  make test
 */
#include <stdio.h>
#include <string.h>
#include "door_lock.h"
#include "card_store.h"
#include "settings.h"
#include "fake_flash.h"

static int g_pass, g_fail;

#define CHECK(c) do {                                                     \
        if (c) g_pass++;                                                  \
        else { g_fail++; printf("  FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } \
    } while (0)

static const uint8_t MASTER[UID_LEN] = MASTER_UID;
static const uint8_t CARD_A[UID_LEN] = { 0x11, 0x22, 0x33, 0x44, 0x44 };
static const uint8_t CARD_B[UID_LEN] = { 0xA1, 0xB2, 0xC3, 0xD4, 0x04 };
static const uint8_t CARD_X[UID_LEN] = { 0xDE, 0xAD, 0xBE, 0xEF, 0x22 };

static uint32_t t;                /* simulated time in ms */

static void fresh(void)
{
    fake_flash_reset();
    card_store_load();
    t = 1000;
}

static void type(door_t *d, const char *keys)
{
    for (; *keys; keys++) {
        door_key(d, *keys, t);
        t += 100;
        door_tick(d, t);
    }
}

static void wait(door_t *d, uint32_t ms)
{
    for (uint32_t i = 0; i < ms; i += 10) {
        t += 10;
        door_tick(d, t);
    }
}

static void card(door_t *d, const uint8_t *uid)
{
    door_card(d, uid, t);
    door_tick(d, t);
}

/* ======================================================== card_store */

static void test_store_add_remove_persist(void)
{
    fresh();
    CHECK(card_store_count() == 0);
    CHECK(card_store_add(CARD_A) == STORE_OK);
    CHECK(card_store_add(CARD_B) == STORE_OK);
    CHECK(card_store_add(CARD_A) == STORE_EXISTS);
    CHECK(card_store_add(MASTER) == STORE_IS_MASTER);
    CHECK(card_store_check(CARD_A) == CARD_SLAVE);
    CHECK(card_store_check(MASTER) == CARD_MASTER);
    CHECK(card_store_check(CARD_X) == CARD_UNKNOWN);

    card_store_load();                          /* "reboot" */
    CHECK(card_store_count() == 2);
    CHECK(card_store_check(CARD_B) == CARD_SLAVE);

    CHECK(card_store_remove(CARD_A) == STORE_OK);
    CHECK(card_store_remove(CARD_A) == STORE_NOT_FOUND);
    card_store_load();
    CHECK(card_store_count() == 1);
    CHECK(card_store_check(CARD_A) == CARD_UNKNOWN);
    CHECK(card_store_check(CARD_B) == CARD_SLAVE);
    CHECK(fake_flash_errors == 0);              /* no illegal flash access */
}

static void test_store_capacity_50(void)
{
    uint8_t uid[UID_LEN] = { 0, 0, 0, 0, 0 };
    fresh();
    for (int i = 0; i < MAX_SLAVE_CARDS; i++) {
        uid[0] = (uint8_t)i;
        uid[4] = (uint8_t)(0x5A ^ i);
        CHECK(card_store_add(uid) == STORE_OK);
    }
    uid[0] = 0xEE;
    CHECK(card_store_add(uid) == STORE_FULL);
    card_store_load();
    CHECK(card_store_count() == MAX_SLAVE_CARDS);   /* all 50 slots usable */
    uid[0] = 49; uid[4] = (uint8_t)(0x5A ^ 49);
    CHECK(card_store_check(uid) == CARD_SLAVE);
    CHECK(fake_flash_errors == 0);
}

static void test_store_power_cut_keeps_old_list(void)
{
    fresh();
    card_store_add(CARD_A);                     /* saved completely */

    /* Power fails while saving the next change: only 3 half-words land */
    fake_flash_power_cut_after = 3;
    card_store_add(CARD_B);
    fake_flash_power_cut_after = -1;

    card_store_load();                          /* boot after power returns */
    CHECK(card_store_count() == 1);             /* old list, not garbage */
    CHECK(card_store_check(CARD_A) == CARD_SLAVE);
    CHECK(card_store_check(CARD_B) == CARD_UNKNOWN);

    /* and the store still works normally afterwards */
    CHECK(card_store_add(CARD_B) == STORE_OK);
    card_store_load();
    CHECK(card_store_count() == 2);
    CHECK(fake_flash_errors == 0);
}

static void test_store_wear_alternates_pages(void)
{
    fresh();
    int before = fake_flash_erase_count;
    for (int i = 0; i < 10; i++) {
        card_store_add(CARD_A);
        card_store_remove(CARD_A);
    }
    CHECK(fake_flash_erase_count - before == 20);   /* one erase per save */
    card_store_load();
    CHECK(card_store_count() == 0);
}

static void test_settings_pin(void)
{
    fresh();
    CHECK(settings_load_pin() == DEFAULT_PIN);  /* empty flash -> default */
    settings_save_pin(4321);
    CHECK(settings_load_pin() == 4321);
    settings_save_pin(0);                       /* "0000" is a valid PIN */
    CHECK(settings_load_pin() == 0);
    CHECK(fake_flash_errors == 0);
}

/* ========================================================= door_lock */

static void test_correct_pin_opens_and_closes_after_10s(void)
{
    door_t d;
    fresh();
    door_init(&d, 1234, t);
    CHECK(strstr(d.lcd[0], "Xin chao") != NULL);

    type(&d, "12");
    CHECK(d.state == ST_PIN && strcmp(d.lcd[1], "**") == 0);   /* digits hidden */
    type(&d, "34");
    CHECK(d.state == ST_DOOR_OPEN && d.door_open == 1);
    CHECK(d.alert_panic == 0);

    wait(&d, 5000);
    CHECK(d.door_open == 1 && strstr(d.lcd[1], "trong vong") != NULL);
    wait(&d, 5200);
    CHECK(d.door_open == 0 && d.state == ST_IDLE);
}

static void test_clear_key(void)
{
    door_t d;
    fresh();
    door_init(&d, 1234, t);
    type(&d, "99#");                   /* typo -> clear */
    CHECK(d.state == ST_PIN && d.digits == 0);
    type(&d, "1234");
    CHECK(d.door_open == 1);
    type(&d, "#");                     /* close early */
    wait(&d, 20);
    CHECK(d.door_open == 0);
}

static void test_panic_pin_opens_silently(void)
{
    door_t d;
    char shown[2][17];
    fresh();
    door_init(&d, 1234, t);
    type(&d, "1234");
    memcpy(shown, d.lcd, sizeof shown);
    wait(&d, 11000);

    type(&d, "5005");
    CHECK(d.door_open == 1);
    CHECK(d.alert_panic == 1);
    CHECK(d.alert_intruder == 0);
    CHECK(memcmp(shown, d.lcd, sizeof shown) == 0);  /* screen identical to normal */
}

static void test_wrong_pin_lockout_and_alert(void)
{
    door_t d;
    fresh();
    door_init(&d, 1234, t);

    for (int i = 1; i <= MAX_WRONG_ATTEMPTS; i++) {
        type(&d, "0000");
        CHECK(d.state == ST_MESSAGE && d.alert_intruder == 0);
        wait(&d, MSG_SHORT_MS + 50);
    }
    type(&d, "0000");                  /* 4th wrong: more than 3 */
    CHECK(d.state == ST_LOCKOUT);
    CHECK(d.alert_intruder == 1);
    d.alert_intruder = 0;              /* main.c clears it after sending */

    type(&d, "1234");                  /* even the right PIN is ignored now */
    CHECK(d.door_open == 0);
    wait(&d, LOCKOUT_STEP_MS);
    CHECK(d.state == ST_IDLE);

    type(&d, "0000");                  /* 5th: lockout grows to 10 s */
    CHECK(d.state == ST_LOCKOUT);
    wait(&d, LOCKOUT_STEP_MS);
    CHECK(d.state == ST_LOCKOUT);
    wait(&d, LOCKOUT_STEP_MS);
    CHECK(d.state == ST_IDLE);
    CHECK(d.alert_intruder == 0);      /* next alert only at the 7th */

    type(&d, "1234");                  /* success resets the counter */
    CHECK(d.door_open == 1 && d.wrong == 0);
}

static void test_lockout_is_capped(void)
{
    door_t d;
    fresh();
    door_init(&d, 1234, t);
    d.wrong = 100;
    type(&d, "0000");
    CHECK(d.state == ST_LOCKOUT);
    CHECK(d.until_ms - t <= LOCKOUT_MAX_MS);
}

static void test_cards(void)
{
    door_t d;
    fresh();
    card_store_add(CARD_A);
    door_init(&d, 1234, t);

    card(&d, CARD_A);
    CHECK(d.door_open == 1);
    wait(&d, DOOR_OPEN_MS + 100);

    card(&d, CARD_X);                  /* unknown card counts as a wrong attempt */
    CHECK(d.door_open == 0 && d.wrong == 1);
    CHECK(strstr(d.lcd[0], "khong hop le") != NULL);
}

static void test_master_add_remove_exit(void)
{
    door_t d;
    fresh();
    door_init(&d, 1234, t);

    card(&d, MASTER);
    CHECK(d.state == ST_ADMIN_ADD);
    card(&d, CARD_B);
    CHECK(strstr(d.lcd[1], "Thanh cong") != NULL);
    wait(&d, MSG_SHORT_MS + 50);
    CHECK(d.state == ST_ADMIN_ADD);    /* stays: can add several cards */
    card(&d, CARD_B);
    CHECK(strstr(d.lcd[1], "da co") != NULL);
    wait(&d, MSG_SHORT_MS + 50);

    card(&d, MASTER);                  /* master again -> remove mode */
    CHECK(d.state == ST_ADMIN_REMOVE);
    card(&d, CARD_X);
    CHECK(strstr(d.lcd[1], "chua them") != NULL);
    wait(&d, MSG_SHORT_MS + 50);

    card(&d, MASTER);                  /* 3rd time -> leave */
    wait(&d, MSG_SHORT_MS + 50);
    CHECK(d.state == ST_IDLE);

    card(&d, CARD_B);                  /* the added card now opens the door */
    CHECK(d.door_open == 1);
    wait(&d, DOOR_OPEN_MS + 100);

    card(&d, MASTER);
    card(&d, MASTER);
    card(&d, CARD_B);                  /* remove it */
    wait(&d, MSG_SHORT_MS + 50);
    type(&d, "#");
    wait(&d, MSG_SHORT_MS + 50);
    card(&d, CARD_B);
    CHECK(d.door_open == 0);
}

static void test_admin_timeout(void)
{
    door_t d;
    fresh();
    door_init(&d, 1234, t);
    card(&d, MASTER);
    wait(&d, 31000);
    CHECK(d.state == ST_IDLE);
}

static void test_change_pin(void)
{
    door_t d;
    fresh();
    door_init(&d, 1234, t);

    type(&d, "*1234");                 /* MODE, old PIN */
    CHECK(d.state == ST_CHG_NEW);
    type(&d, "8888");
    CHECK(d.state == ST_CHG_CONFIRM);
    type(&d, "8888");
    CHECK(strstr(d.lcd[1], "thanh cong") != NULL);
    CHECK(settings_load_pin() == 8888);   /* saved to flash */
    wait(&d, MSG_SHORT_MS + 50);

    type(&d, "1234");                  /* old PIN no longer works */
    CHECK(d.door_open == 0);
    wait(&d, MSG_SHORT_MS + 50);
    type(&d, "8888");
    CHECK(d.door_open == 1);
}

static void test_change_pin_errors(void)
{
    door_t d;
    fresh();
    door_init(&d, 1234, t);

    type(&d, "*0000");                 /* wrong old PIN */
    CHECK(d.wrong == 1);
    wait(&d, MSG_SHORT_MS + 50);

    type(&d, "*1234" "1111" "2222");   /* confirmation differs */
    CHECK(strstr(d.lcd[0], "khong khop") != NULL);
    CHECK(d.pin == 1234);
    wait(&d, MSG_SHORT_MS + 50);

    type(&d, "*1234" "5005");          /* panic PIN can't become user PIN */
    CHECK(d.state == ST_MESSAGE && d.pin == 1234);
    wait(&d, MSG_SHORT_MS + 50);

    type(&d, "*12#");                  /* cancel */
    wait(&d, MSG_SHORT_MS + 50);
    CHECK(d.state == ST_IDLE && d.pin == 1234);
}

static void test_pin_timeout(void)
{
    door_t d;
    fresh();
    door_init(&d, 1234, t);
    type(&d, "12");
    wait(&d, PIN_TIMEOUT_MS + 100);
    CHECK(d.state == ST_IDLE);
    type(&d, "34");                    /* must not complete "1234" */
    CHECK(d.door_open == 0);
}

static void test_inputs_ignored_while_open(void)
{
    door_t d;
    fresh();
    card_store_add(CARD_A);
    door_init(&d, 1234, t);
    type(&d, "1234");
    card(&d, CARD_X);                  /* unknown card while open: ignored */
    type(&d, "0000");
    CHECK(d.wrong == 0 && d.door_open == 1);
}

static void test_timer_wraparound(void)
{
    door_t d;
    fresh();
    t = 0xFFFFFFFFu - 3000;            /* ms counter about to wrap */
    door_init(&d, 1234, t);
    type(&d, "1234");
    CHECK(d.door_open == 1);
    wait(&d, 5000);
    CHECK(d.door_open == 1);           /* must not close early at wrap */
    wait(&d, 5200);
    CHECK(d.door_open == 0);
}

static void test_lcd_lines_fit(void)
{
    door_t d;
    fresh();
    door_init(&d, 1234, t);
    d.wrong = 2;
    type(&d, "0000");
    CHECK(strlen(d.lcd[0]) <= 16 && strlen(d.lcd[1]) <= 16);
}

int main(void)
{
    printf("card_store / settings\n");
    test_store_add_remove_persist();
    test_store_capacity_50();
    test_store_power_cut_keeps_old_list();
    test_store_wear_alternates_pages();
    test_settings_pin();

    printf("door_lock\n");
    test_correct_pin_opens_and_closes_after_10s();
    test_clear_key();
    test_panic_pin_opens_silently();
    test_wrong_pin_lockout_and_alert();
    test_lockout_is_capped();
    test_cards();
    test_master_add_remove_exit();
    test_admin_timeout();
    test_change_pin();
    test_change_pin_errors();
    test_pin_timeout();
    test_inputs_ignored_while_open();
    test_timer_wraparound();
    test_lcd_lines_fit();

    printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
