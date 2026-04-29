/**
 * @file    Clock_Mode.c
 * @brief   Digital clock mode using software RTC (SysTick-based)
 *
 * Display layout (4 lines x 16 chars):
 *   +-------------+
 *   |  HH:MM:SS   |
 *   +-------------+
 *   UP 00:01:23
 *
 * Colon blinks every 500ms. Uptime shows time since clock mode started.
 */

#include "Clock_Mode.h"
#include "App.h"
#include "OLED.h"
#include "Button.h"
#include "SysTick.h"

/*==============================================================================
 * Private Variables
 *============================================================================*/

/* Software RTC counters */
static uint8_t  g_hours   = 0u;
static uint8_t  g_minutes = 0u;
static uint8_t  g_seconds = 0u;

/* Timing bases */
static uint32_t g_start_tick   = 0u;
static uint32_t g_last_tick    = 0u;
static uint32_t g_last_colon   = 0u;

/* Display state */
static uint8_t  g_colon_show   = 1u;
static uint8_t  g_need_refresh = 1u;

/*==============================================================================
 * Private Helpers
 *============================================================================*/

static void Clock_DrawBorder(void)
{
    uint8_t col;

    /* Line 1: top border "+-------------+" */
    OLED_ShowChar(1, 1, '+');
    for (col = 2u; col <= 15u; col++)
    {
        OLED_ShowChar(1, col, '-');
    }
    OLED_ShowChar(1, 16, '+');

    /* Line 3: bottom border "+-------------+" */
    OLED_ShowChar(3, 1, '+');
    for (col = 2u; col <= 15u; col++)
    {
        OLED_ShowChar(3, col, '-');
    }
    OLED_ShowChar(3, 16, '+');
}

static void Clock_DrawTime(void)
{
    char buf[17];  /* 16 chars + null */

    /* "|  HH:MM:SS      |" — 16 chars, right | at col 16 matches border + */
    buf[0]  = '|';
    buf[1]  = ' ';
    buf[2]  = '0' + (g_hours   / 10u);
    buf[3]  = '0' + (g_hours   % 10u);
    buf[4]  = g_colon_show ? ':' : ' ';
    buf[5]  = '0' + (g_minutes / 10u);
    buf[6]  = '0' + (g_minutes % 10u);
    buf[7]  = g_colon_show ? ':' : ' ';
    buf[8]  = '0' + (g_seconds / 10u);
    buf[9]  = '0' + (g_seconds % 10u);
    buf[10] = ' ';
    buf[11] = ' ';
    buf[12] = ' ';
    buf[13] = ' ';
    buf[14] = ' ';
    buf[15] = '|';
    buf[16] = '\0';

    OLED_ShowString(2, 1, buf);
}

static void Clock_DrawUptime(void)
{
    uint32_t elapsed = (SysTick_GetTick() - g_start_tick) / 1000u;
    uint32_t uh = elapsed / 3600u;
    uint32_t um = (elapsed % 3600u) / 60u;
    uint32_t us = elapsed % 60u;

    char buf[17];
    buf[0]  = 'U';
    buf[1]  = 'P';
    buf[2]  = ' ';
    buf[3]  = '0' + (uh / 10u);
    buf[4]  = '0' + (uh % 10u);
    buf[5]  = ':';
    buf[6]  = '0' + (um / 10u);
    buf[7]  = '0' + (um % 10u);
    buf[8]  = ':';
    buf[9]  = '0' + (us / 10u);
    buf[10] = '0' + (us % 10u);
    buf[11] = '\0';

    OLED_ShowString(4, 1, buf);
}

/*==============================================================================
 * Public API
 *============================================================================*/

void Clock_Init(void)
{
    g_hours         = 12u;
    g_minutes       = 0u;
    g_seconds       = 0u;
    g_start_tick    = SysTick_GetTick();
    g_last_tick     = g_start_tick;
    g_last_colon    = g_start_tick;
    g_colon_show    = 1u;
    g_need_refresh  = 1u;

    OLED_Clear();
    Clock_DrawBorder();
    Clock_DrawTime();
    Clock_DrawUptime();
    g_need_refresh = 0u;
}

void Clock_Loop(void)
{
    uint32_t now = SysTick_GetTick();

    /* Check for exit */
    if (Button_IsPressed(BTN_OK))
    {
        App_SwitchMode(APP_MODE_MENU);
        return;
    }

    /* Update seconds */
    if ((now - g_last_tick) >= 1000u)
    {
        g_last_tick = now;
        g_seconds++;

        if (g_seconds >= 60u)
        {
            g_seconds = 0u;
            g_minutes++;
            if (g_minutes >= 60u)
            {
                g_minutes = 0u;
                g_hours++;
                if (g_hours >= 24u)
                {
                    g_hours = 0u;
                }
            }
        }

        g_need_refresh = 1u;
    }

    /* Colon blink every 500ms */
    if ((now - g_last_colon) >= 500u)
    {
        g_last_colon = now;
        g_colon_show = !g_colon_show;
        g_need_refresh = 1u;
    }

    /* Redraw only when something changed */
    if (g_need_refresh != 0u)
    {
        Clock_DrawTime();
        Clock_DrawUptime();
        g_need_refresh = 0u;
    }
}
