/**
 * @file    main.c
 * @brief   Desktop Multi-function Gadget - Entry Point
 *
 * Hardware: STM32F103C8T6 (Blue Pill) + SSD1306 OLED 128x64 (I2C)
 * Features: Digital clock, Snake game, Breakout game, Temp/Humi display, Settings
 *
 * Button mapping:
 *   PA6  - UP    (navigate/up)
 *   PA2  - DOWN  (navigate/down)
 *   PA9  - OK    (confirm/launch/select) [VCC]
 *   PB12 - BACK  (return to menu) [VCC]
 */

#include "App.h"

int main(void)
{
    App_Init();

    while (1)
    {
        App_Loop();
    }
}
