#include "stm32f10x.h"
#include "timebase.h"

static volatile uint32_t s_ms;      /* volatile: changed inside an interrupt */

void timebase_init(void)
{
    /* SystemCoreClock = 72 MHz -> one interrupt every 72000 cycles = 1 ms */
    SysTick_Config(SystemCoreClock / 1000);
}

/* Interrupt handler: the name must match the vector table in startup file */
void SysTick_Handler(void)
{
    s_ms++;
}

uint32_t millis(void)
{
    return s_ms;                    /* 32-bit read is atomic on Cortex-M3 */
}

void delay_ms(uint32_t ms)
{
    uint32_t start = millis();
    while ((uint32_t)(millis() - start) < ms) {
    }
}
