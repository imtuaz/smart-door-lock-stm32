#include "board.h"
#include "servo.h"

void servo_init(void)
{
    GPIO_InitTypeDef        g;
    TIM_TimeBaseInitTypeDef tb;
    TIM_OCInitTypeDef       oc;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);

    g.GPIO_Pin   = GPIO_Pin_9;
    g.GPIO_Mode  = GPIO_Mode_AF_PP;          /* pin driven by the timer */
    g.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOB, &g);

    TIM_TimeBaseStructInit(&tb);
    tb.TIM_Prescaler     = 72 - 1;           /* 72 MHz / 72 = 1 MHz */
    tb.TIM_Period        = 20000 - 1;        /* 20 ms */
    tb.TIM_ClockDivision = TIM_CKD_DIV1;
    tb.TIM_CounterMode   = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM4, &tb);

    TIM_OCStructInit(&oc);
    oc.TIM_OCMode      = TIM_OCMode_PWM1;    /* high while CNT < CCR4 */
    oc.TIM_OutputState = TIM_OutputState_Enable;
    oc.TIM_OCPolarity  = TIM_OCPolarity_High;
    oc.TIM_Pulse       = 0;                  /* start with no pulse */
    TIM_OC4Init(TIM4, &oc);
    TIM_OC4PreloadConfig(TIM4, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(TIM4, ENABLE);
    TIM_Cmd(TIM4, ENABLE);
}

void servo_write_us(uint16_t pulse_us)
{
    TIM_SetCompare4(TIM4, pulse_us);         /* 1 tick = 1 us */
}

void servo_release(void)
{
    TIM_SetCompare4(TIM4, 0);
}
