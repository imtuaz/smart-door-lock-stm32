#include "board.h"
#include "keypad.h"

#define SCAN_PERIOD_MS 10      /* sample the keypad every 10 ms           */
#define STABLE_COUNT   3       /* 3 equal samples in a row = 30 ms debounce */

static const char k_map[3][4] = {          /* [column][row] */
    { '1', '4', '7', '*' },
    { '2', '5', '8', '0' },
    { '3', '6', '9', '#' }
};
static const uint16_t k_col[3] = { GPIO_Pin_4, GPIO_Pin_5, GPIO_Pin_6 };
static const uint16_t k_row[4] = { GPIO_Pin_0, GPIO_Pin_1, GPIO_Pin_2, GPIO_Pin_3 };

static uint32_t s_last_scan;
static char     s_candidate;    /* key seen in the last samples   */
static uint8_t  s_same;         /* how many samples it was stable */
static char     s_reported;     /* key currently held (reported)  */

void keypad_init(void)
{
    GPIO_InitTypeDef g;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    g.GPIO_Pin   = KP_ROW_PINS;
    g.GPIO_Mode  = GPIO_Mode_IPU;          /* idle = 1, pressed = 0 */
    g.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(KP_PORT, &g);

    g.GPIO_Pin   = KP_COL_PINS;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_Init(KP_PORT, &g);
    GPIO_SetBits(KP_PORT, KP_COL_PINS);    /* all columns inactive (high) */
}

/* Drive one column low at a time; a pressed key connects it to its row,
 * so that row reads 0. Returns the first key found, or 0. */
static char scan(void)
{
    for (int c = 0; c < 3; c++) {
        GPIO_SetBits(KP_PORT, KP_COL_PINS);
        GPIO_ResetBits(KP_PORT, k_col[c]);
        for (volatile int d = 0; d < 50; d++) {
        }                                   /* let the line settle (~5 us) */
        for (int r = 0; r < 4; r++)
            if (GPIO_ReadInputDataBit(KP_PORT, k_row[r]) == Bit_RESET) {
                GPIO_SetBits(KP_PORT, KP_COL_PINS);
                return k_map[c][r];
            }
    }
    GPIO_SetBits(KP_PORT, KP_COL_PINS);
    return 0;
}

char keypad_poll(uint32_t now_ms)
{
    if ((uint32_t)(now_ms - s_last_scan) < SCAN_PERIOD_MS)
        return 0;
    s_last_scan = now_ms;

    char k = scan();
    if (k == s_candidate) {
        if (s_same < STABLE_COUNT)
            s_same++;
    } else {
        s_candidate = k;
        s_same = 1;
    }

    /* Report only the moment a key becomes stably pressed (not repeats) */
    if (s_same == STABLE_COUNT && s_candidate != s_reported) {
        s_reported = s_candidate;
        return s_reported;              /* 0 when released: nothing to do */
    }
    return 0;
}
