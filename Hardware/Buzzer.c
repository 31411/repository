#include "stm32f10x.h"
#include "stm32f10x_gpio.h"
#include "stm32f10x_tim.h"
#include "stm32f10x_rcc.h"
#include "Buzzer.h"
#include "SysTick.h"

/*
 * Buzzer driver for STM32F103C8T6
 * Passive buzzer on PA4 (TIM2_CH1)
 * Frequency range: 100 - 4000 Hz
 *
 * TIM2 clock = 72 MHz (APB1 timer clock with x2 multiplier)
 * Prescaler = 71  =>  TIM2 counter clock = 1 MHz
 * ARR = (1000000 / frequency_hz) - 1
 * CCR = ARR / 2  =>  50% duty cycle
 */

/* ------------------------------------------------------------------------- */
void Buzzer_Init(void)
{
    GPIO_InitTypeDef    gpio;
    TIM_TimeBaseInitTypeDef tim_base;
    TIM_OCInitTypeDef   oc;

    /* Enable clocks for GPIOA and TIM2 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    /* Configure PA4 as alternate function push-pull output (TIM2_CH1) */
    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin   = GPIO_Pin_4;
    gpio.GPIO_Mode  = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpio);

    /* TIM2 time base: prescaler 71, counter up, no auto-reload preload yet */
    TIM_TimeBaseStructInit(&tim_base);
    tim_base.TIM_Prescaler         = 71;            /* 72 MHz / 72 = 1 MHz */
    tim_base.TIM_CounterMode       = TIM_CounterMode_Up;
    tim_base.TIM_Period            = 0xFFFF;        /* will be set per call */
    tim_base.TIM_ClockDivision     = TIM_CKD_DIV1;
    tim_base.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM2, &tim_base);

    /* Configure channel 1 as PWM mode 1, active high */
    TIM_OCStructInit(&oc);
    oc.TIM_OCMode      = TIM_OCMode_PWM1;
    oc.TIM_OutputState = TIM_OutputState_Enable;
    oc.TIM_Pulse       = 0;                         /* start with 0 duty */
    oc.TIM_OCPolarity  = TIM_OCPolarity_High;
    TIM_OC1Init(TIM2, &oc);

    /* Enable auto-reload preload for glitch-free frequency changes */
    TIM_ARRPreloadConfig(TIM2, ENABLE);

    /* Start with buzzer off (TIM2 disabled) */
    TIM_Cmd(TIM2, DISABLE);
}

/* ------------------------------------------------------------------------- */
void Buzzer_On(uint16_t frequency_hz)
{
    uint16_t period;

    /* Clamp frequency to valid range */
    if (frequency_hz < 100)
        frequency_hz = 100;
    if (frequency_hz > 4000)
        frequency_hz = 4000;

    /*
     * Timer runs at 1 MHz (after prescaler).
     * period = (1000000 / frequency_hz) - 1
     */
    period = (uint16_t)((1000000U / (uint32_t)frequency_hz) - 1U);

    TIM2->ARR = period;
    TIM2->CCR1 = period >> 1;                   /* 50 % duty cycle */

    /* Generate update event to load new ARR */
    TIM2->EGR |= TIM_EGR_UG;

    /* Enable TIM2 */
    TIM_Cmd(TIM2, ENABLE);
}

/* ------------------------------------------------------------------------- */
void Buzzer_Off(void)
{
    TIM_Cmd(TIM2, DISABLE);

    /* Drive output low to avoid residual coupling */
    TIM2->CCR1 = 0;
}

/* ------------------------------------------------------------------------- */
void Buzzer_Beep(uint16_t frequency_hz, uint16_t duration_ms)
{
    Buzzer_On(frequency_hz);
    SysTick_Delay(duration_ms);
    Buzzer_Off();
}
