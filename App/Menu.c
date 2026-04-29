/******************************************************************************
 * Menu.c — Scrollable text menu on OLED 128x64
 *
 * Displays 3 of 5 items at a time on a 4-line OLED (line 0 = title).
 * BTN_UP/BTN_DOWN: navigate with wrap-around.
 * BTN_OK:         switch to the selected mode.
 *****************************************************************************/

#include "Menu.h"
#include "App.h"
#include "Button.h"
#include "OLED.h"

/*==============================================================================
 * Constants
 *============================================================================*/

#define MENU_ITEM_COUNT     5u
#define MENU_VISIBLE_COUNT  3u
#define MENU_LINE_TITLE     1u
#define MENU_LINE_FIRST     2u

/*==============================================================================
 * Menu item descriptor
 *============================================================================*/

typedef struct {
    const char *Label;
    App_Mode_t  Mode;
} Menu_Item_t;

/*==============================================================================
 * Menu item table
 *============================================================================*/

static const Menu_Item_t MenuItems[MENU_ITEM_COUNT] = {
    {"[1] Clock    ",    APP_MODE_CLOCK},
    {"[2] Snake    ",    APP_MODE_SNAKE},
    {"[3] Breakout ",    APP_MODE_BREAKOUT},
    {"[4] Temp/Humi",    APP_MODE_TEMP_HUMI},
    {"[5] Settings ",    APP_MODE_SETTINGS},
};

/*==============================================================================
 * Internal state
 *============================================================================*/

static int8_t Cursor       = 0;   /* currently selected item (0 .. 4) */
static int8_t ScrollOffset = 0;   /* index of the first visible item   */
static int8_t LastCursor   = 0;   /* persisted across mode switches    */

/*==============================================================================
 * Internal helpers
 *============================================================================*/

/**
 * Redraw the entire menu on the OLED.
 */
static void Menu_Draw(void)
{
    uint8_t i;
    int8_t  itemIndex;

    OLED_Clear();

    /* --- Title line (centered) --- */
    OLED_ShowString(MENU_LINE_TITLE, 4u, "== MENU ==");

    /* --- Visible items --- */
    for (i = 0u; i < MENU_VISIBLE_COUNT; i++)
    {
        itemIndex = ScrollOffset + (int8_t)i;
        if (itemIndex >= MENU_ITEM_COUNT)
        {
            break;
        }

        /* Build a 17-byte buffer (16 chars + null terminator).
         * First char is either '>' (selected) or ' ' (not selected). */
        char       buf[17u];
        const char *src = MenuItems[itemIndex].Label;
        uint8_t    j;

        buf[0u] = (itemIndex == Cursor) ? '>' : ' ';

        for (j = 1u; j < 16u; j++)
        {
            if (*src != '\0')
            {
                buf[j] = *src++;
            }
            else
            {
                buf[j] = ' ';
            }
        }
        buf[16u] = '\0';

        OLED_ShowString(MENU_LINE_FIRST + i, 1u, buf);
    }
}

/*==============================================================================
 * Public API
 *============================================================================*/

void Menu_Init(void)
{
    /* Restore last cursor position (saved from previous visit) */
    Cursor       = LastCursor;
    ScrollOffset = 0;

    /* Adjust scroll so cursor is visible */
    if (Cursor > MENU_ITEM_COUNT - MENU_VISIBLE_COUNT)
    {
        ScrollOffset = MENU_ITEM_COUNT - MENU_VISIBLE_COUNT;
    }
    else
    {
        ScrollOffset = 0;
    }

    Menu_Draw();
}

void Menu_Loop(void)
{
    int8_t oldCursor  = Cursor;
    int8_t oldOffset  = ScrollOffset;
    uint8_t redraw    = 0u;

    /*--------------------------------------------------------------------------
     * Handle UP button (wrap-around)
     *------------------------------------------------------------------------*/
    if (Button_IsPressed(BTN_UP))
    {
        if (Cursor > 0)
        {
            Cursor--;
        }
        else
        {
            Cursor = MENU_ITEM_COUNT - 1;   /* wrap to bottom */
        }
    }

    /*--------------------------------------------------------------------------
     * Handle DOWN button (wrap-around)
     *------------------------------------------------------------------------*/
    if (Button_IsPressed(BTN_DOWN))
    {
        if (Cursor < MENU_ITEM_COUNT - 1)
        {
            Cursor++;
        }
        else
        {
            Cursor = 0;                     /* wrap to top */
        }
    }

    /*--------------------------------------------------------------------------
     * Adjust scroll offset so the cursor is always visible
     *------------------------------------------------------------------------*/
    if (Cursor < ScrollOffset)
    {
        ScrollOffset = Cursor;
    }
    else if (Cursor >= ScrollOffset + MENU_VISIBLE_COUNT)
    {
        ScrollOffset = Cursor - MENU_VISIBLE_COUNT + 1;
    }

    /* Clamp scroll offset to valid range [0 .. (N - visible)] */
    {
        const int8_t maxOffset = MENU_ITEM_COUNT - MENU_VISIBLE_COUNT;
        if (ScrollOffset > maxOffset)
        {
            ScrollOffset = maxOffset;
        }
        if (ScrollOffset < 0)
        {
            ScrollOffset = 0;
        }
    }

    /*--------------------------------------------------------------------------
     * Redraw if selection or scroll position changed
     *------------------------------------------------------------------------*/
    if ((Cursor != oldCursor) || (ScrollOffset != oldOffset))
    {
        redraw = 1u;
    }

    if (redraw)
    {
        Menu_Draw();
    }

    /* Handle OK button — save cursor position, switch to the selected mode */
    if (Button_IsPressed(BTN_OK))
    {
        LastCursor = Cursor;
        App_SwitchMode(MenuItems[Cursor].Mode);
    }
}
