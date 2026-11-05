#include "board.h"
#include "alert.h"
#include "config.h"

static const uint16_t k_pin[2] = { ALERT_PIN_INTRUDER, ALERT_PIN_PANIC };
static uint32_t s_start[2];
static uint8_t  s_active[2];

void alert_init(void)
{
    GPIO_InitTypeDef g;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    g.GPIO_Pin   = ALERT_PIN_INTRUDER | ALERT_PIN_PANIC;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    g.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(ALERT_PORT, &g);
    GPIO_SetBits(ALERT_PORT, ALERT_PIN_INTRUDER | ALERT_PIN_PANIC);   /* idle high */
}

void alert_send(alert_t which, uint32_t now_ms)
{
    GPIO_ResetBits(ALERT_PORT, k_pin[which]);
    s_start[which]  = now_ms;
    s_active[which] = 1;
}

void alert_update(uint32_t now_ms)
{
    for (int i = 0; i < 2; i++)
        if (s_active[i] && (uint32_t)(now_ms - s_start[i]) >= ALERT_PULSE_MS) {
            GPIO_SetBits(ALERT_PORT, k_pin[i]);
            s_active[i] = 0;
        }
}
