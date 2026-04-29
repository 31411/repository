/**
 * @file    Settings.c
 * @brief   Settings / About page for OLED display.
 *          Cycles through 3 info pages with BTN_UP / BTN_DOWN.
 *          BTN_OK returns to the main menu.
 */

#include "Settings.h"
#include "App.h"
#include "OLED.h"
#include "Button.h"

/* Constants ----------------------------------------------------------------*/
#define SETTINGS_PAGE_COUNT     3u

/* Page content -------------------------------------------------------------*/
typedef struct {
    const char *line1;
    const char *line2;
    const char *line3;
    const char *line4;
} SettingsPage_t;

static const SettingsPage_t s_pages[SETTINGS_PAGE_COUNT] = {
    /* Page 1: About device */
    {
        .line1 = "== System Info ==",
        .line2 = "Desktop Gadget",
        .line3 = "Version: v1.0",
        .line4 = "MCU: STM32F103C8"
    },
    /* Page 2: Display info */
    {
        .line1 = "== Display Info ==",
        .line2 = "OLED Type: SSD1306",
        .line3 = "Resolution: 128x64",
        .line4 = "I2C on PB8/PB9"
    },
    /* Page 3: Controls */
    {
        .line1 = "== Controls ==",
        .line2 = "UP: PA0  DOWN: PA1",
        .line3 = "OK:  PA2",
        .line4 = "OK to exit"
    }
};

/* Local state --------------------------------------------------------------*/
static uint8_t s_current_page = 0u;
static uint8_t s_need_refresh = 1u;

/* Render current page to OLED ---------------------------------------------*/
static void Settings_Render(void)
{
    if (s_current_page >= SETTINGS_PAGE_COUNT)
    {
        s_current_page = 0u;
    }

    const SettingsPage_t *pg = &s_pages[s_current_page];

    OLED_Clear();
    OLED_ShowString(1, 1, pg->line1);
    OLED_ShowString(2, 1, pg->line2);
    OLED_ShowString(3, 1, pg->line3);
    OLED_ShowString(4, 1, pg->line4);
}

/* Public API ---------------------------------------------------------------*/

void Settings_Init(void)
{
    s_current_page = 0u;
    s_need_refresh = 1u;
    Settings_Render();
}

void Settings_Loop(void)
{
    /* BTN_OK -> exit to main menu */
    if (Button_IsPressed(BTN_OK))
    {
        App_SwitchMode(APP_MODE_MENU);
        return;
    }

    /* BTN_UP -> previous page */
    if (Button_IsPressed(BTN_UP))
    {
        if (s_current_page == 0u)
            s_current_page = SETTINGS_PAGE_COUNT - 1u;
        else
            s_current_page--;

        Settings_Render();
    }

    /* BTN_DOWN -> next page */
    if (Button_IsPressed(BTN_DOWN))
    {
        s_current_page++;
        if (s_current_page >= SETTINGS_PAGE_COUNT)
            s_current_page = 0u;

        Settings_Render();
    }
}
