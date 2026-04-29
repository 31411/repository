#ifndef __SYSTICK_H
#define __SYSTICK_H

#include <stdint.h>

/**
 * @brief  Initialize SysTick timer at given frequency (Hz)
 *         Configures SysTick to fire an interrupt every 1 ms
 */
void SysTick_Init(void);

/**
 * @brief  Get system tick count (milliseconds since boot)
 * @return 32-bit tick counter, rolls over every ~49.7 days
 */
uint32_t SysTick_GetTick(void);

/**
 * @brief  Busy-wait delay using SysTick counter
 * @param  ms  Delay in milliseconds (max reliable: ~49 days)
 */
void SysTick_Delay(uint32_t ms);

#endif /* __SYSTICK_H */
