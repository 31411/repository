#include "App.h"
#include "Menu.h"
#include "Clock_Mode.h"
#include "Snake_Game.h"
#include "Breakout_Game.h"
#include "Temp_Humi.h"
#include "Settings.h"
#include "Button.h"
#include "OLED.h"
#include "SysTick.h"
#include "Buzzer.h"

/* Private variables ---------------------------------------------------------*/
static App_Mode_t g_app_mode = APP_MODE_MENU;

/* Mode function table -------------------------------------------------------*/
typedef struct {
    void (*Init)(void);
    void (*Loop)(void);
} App_ModeEntry_t;

static const App_ModeEntry_t g_mode_table[APP_MODE_COUNT] = {
    [APP_MODE_MENU]      = { .Init = Menu_Init,      .Loop = Menu_Loop      },
    [APP_MODE_CLOCK]     = { .Init = Clock_Init,     .Loop = Clock_Loop     },
    [APP_MODE_SNAKE]     = { .Init = Snake_Init,     .Loop = Snake_Loop     },
    [APP_MODE_BREAKOUT]  = { .Init = Breakout_Init,  .Loop = Breakout_Loop  },
    [APP_MODE_TEMP_HUMI] = { .Init = TempHumi_Init,  .Loop = TempHumi_Loop  },
    [APP_MODE_SETTINGS]  = { .Init = Settings_Init,  .Loop = Settings_Loop  }
};

/* Public functions ----------------------------------------------------------*/

void App_Init(void)
{
    /* Initialize hardware drivers */
    OLED_Init();
    Button_Init();
    /* Buzzer_Init() disabled — PA4 used for OK button */
    SysTick_Init();

    /* Show boot screen — single line, centered */
    OLED_Clear();
    OLED_ShowString(2, 3, "Desk Gadget");

    /* Wait 1.5 seconds so user can see boot screen */
    SysTick_Delay(1500u);

    /* Enter main menu */
    g_app_mode = APP_MODE_MENU;
    g_mode_table[g_app_mode].Init();
}

void App_Loop(void)
{
    /* Update button states each cycle (called every ~10ms) */
    Button_Update();

    /* Run current mode's loop */
    g_mode_table[g_app_mode].Loop();

    /* Global BACK button: return to menu from any mode */
    if ((g_app_mode != APP_MODE_MENU) && Button_IsPressed(BTN_BACK))
    {
        App_SwitchMode(APP_MODE_MENU);
    }

    /* Fixed timing: each loop cycle = ~10ms */
    SysTick_Delay(10u);
}

void App_SwitchMode(App_Mode_t mode)
{
    if (mode < APP_MODE_COUNT)
    {
        /* Transition animation: vertical wipe top-to-bottom */
        for (uint8_t page = 0u; page < 8u; page++)
        {
            OLED_SetCursor(page, 0u);
            for (uint8_t col = 0u; col < 128u; col++)
            {
                OLED_WriteData(0x00);
            }
            SysTick_Delay(25u);
        }

        g_app_mode = mode;
        g_mode_table[g_app_mode].Init();
    }
}

App_Mode_t App_GetMode(void)
{
    return g_app_mode;
}
