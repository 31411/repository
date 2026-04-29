#include "SysTick.h"
#include "stm32f10x.h"

/* Private variables ---------------------------------------------------------*/
static volatile uint32_t g_sys_tick = 0u;

/* Public functions ----------------------------------------------------------*/

void SysTick_Init(void)
{
    /* Configure SysTick to generate an interrupt every 1 ms
       SystemCoreClock is 72 MHz (HSE 8MHz * 9 PLL) for Blue Pill
       Reload value = 72000000 / 1000 - 1 = 71999 */
    if (SysTick_Config(SystemCoreClock / 1000u) != 0)
    {
        /* Configuration failed: trap here */
        while (1u) { }
    }

    /* Set SysTick priority to lowest (15 = 0xF, group 4 bits) */
    NVIC_SetPriority(SysTick_IRQn, 0x0Fu);
}

uint32_t SysTick_GetTick(void)
{
    uint32_t tick;

    /* Atomic read in case of interrupt preemption */
    do
    {
        tick = g_sys_tick;
    } while (tick != g_sys_tick);

    return tick;
}

void SysTick_Delay(uint32_t ms)
{
    uint32_t start = SysTick_GetTick();

    while ((SysTick_GetTick() - start) < ms)
    {
        /* Spin-wait */
    }
}

/**
 * @brief  SysTick interrupt handler (declared in startup as SysTick_Handler)
 */
void SysTick_Handler(void)
{
    g_sys_tick++;
}
