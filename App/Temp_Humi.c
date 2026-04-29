#include "Temp_Humi.h"
#include "App.h"
#include "OLED.h"
#include "Button.h"
#include "SysTick.h"

/*==============================================================================
 * Private Constants
 *============================================================================*/

/* Update interval for value recalculation and display refresh (ms) */
#define UPDATE_MS            500u

/* Sine table size */
#define SINE_TABLE_SIZE      64u

/* Oscillation period (ms) — one full sine cycle */
#define OSCILLATION_PERIOD   20000u

/* Temperature range: 20.0 - 30.0 °C (stored as int16: value * 10) */
#define TEMP_MIN             200       /* 20.0 °C */
#define TEMP_MAX             300       /* 30.0 °C */
#define TEMP_AMPLITUDE       50        /* (TEMP_MAX - TEMP_MIN) / 2 */
#define TEMP_MIDPOINT        250       /* (TEMP_MAX + TEMP_MIN) / 2 */

/* Humidity range: 40% - 80% */
#define HUMI_MIN             40u
#define HUMI_MAX             80u
#define HUMI_AMPLITUDE       20u       /* (HUMI_MAX - HUMI_MIN) / 2 */
#define HUMI_MIDPOINT        60u       /* (HUMI_MAX + HUMI_MIN) / 2 */

/* Bar display length (segments) */
#define BAR_SEGMENTS         8u

/* Comfort thresholds */
#define COMFORT_TEMP_LOW     220       /* 22.0 °C */
#define COMFORT_TEMP_HIGH    270       /* 27.0 °C */
#define COMFORT_HUMI_LOW     40u
#define COMFORT_HUMI_HIGH    65u

/*==============================================================================
 * Precomputed Sine Table
 *
 * sin(2*pi*i/64) * 1000  for i = 0..63
 * Gives values in range [-1000, 1000].
 *============================================================================*/
static const int16_t g_sine_table[SINE_TABLE_SIZE] = {
      0,   98,  195,  290,  382,  471,  555,  634,
    707,  773,  831,  881,  923,  956,  980,  995,
   1000,  995,  980,  956,  923,  881,  831,  773,
    707,  634,  555,  471,  382,  290,  195,   98,
      0,  -98, -195, -290, -382, -471, -555, -634,
   -707, -773, -831, -881, -923, -956, -980, -995,
  -1000, -995, -980, -956, -923, -881, -831, -773,
   -707, -634, -555, -471, -382, -290, -195,  -98
};

/*==============================================================================
 * Private Variables
 *============================================================================*/

/* Last update tick */
static uint32_t g_last_tick = 0u;

/* Dirty flag: set when values change and display needs refresh */
static uint8_t  g_need_refresh = 1u;

/* Current simulated values */
/* Temperature in tenths of °C (e.g., 255 = 25.5 °C) */
static int16_t  g_temp_x10 = TEMP_MIDPOINT;

/* Humidity in percent (0-100) */
static uint8_t  g_humidity = HUMI_MIDPOINT;

/*==============================================================================
 * Private Helpers
 *============================================================================*/

/**
 * @brief  Simulate temperature and humidity values using sine-wave
 *         oscillation.
 *
 *         Temperature oscillates between 20.0-30.0 °C with a period
 *         of ~20 seconds.
 *         Humidity oscillates between 40-80% with the same period but
 *         90-degree phase offset, creating a realistic coupled variation.
 */
static void TempHumi_Simulate(void)
{
    uint32_t now   = SysTick_GetTick();
    uint32_t phase = now % OSCILLATION_PERIOD;

    /* Index into sine table: map [0 .. OSCILLATION_PERIOD) to [0 .. SINE_TABLE_SIZE) */
    uint32_t idx = (phase * SINE_TABLE_SIZE) / OSCILLATION_PERIOD;

    int16_t sine_val = g_sine_table[idx];

    /* Temperature: midpoint ± amplitude */
    g_temp_x10 = TEMP_MIDPOINT + (int16_t)((int32_t)sine_val * TEMP_AMPLITUDE / 1000);

    /* Humidity: midpoint ± amplitude, with 90-degree (16-entry) phase offset */
    uint32_t hum_idx = (idx + 16u) % SINE_TABLE_SIZE;
    int16_t hum_sine = g_sine_table[hum_idx];
    int32_t hum_val  = (int32_t)HUMI_MIDPOINT + ((int32_t)hum_sine * (int32_t)HUMI_AMPLITUDE / 1000);

    /* Clamp to valid range */
    if (hum_val < HUMI_MIN) hum_val = HUMI_MIN;
    if (hum_val > HUMI_MAX) hum_val = HUMI_MAX;
    g_humidity = (uint8_t)hum_val;
}

/**
 * @brief  Draw the title line.
 *         Line 1: "-- TEMP/HUMI --"
 */
static void TempHumi_DrawTitle(void)
{
    OLED_ShowString(1, 1, "-- TEMP/HUMI --");
}

/**
 * @brief  Draw the visual bar for a given percentage (0-100).
 *
 *         Uses '#' for filled segments and '-' for empty segments.
 *         Total length = BAR_SEGMENTS characters.
 *
 * @param  line   OLED line number (1-4)
 * @param  col    Starting column position
 * @param  pct    Fill percentage (0-100)
 */
static void TempHumi_DrawBar(uint8_t line, uint8_t col, uint8_t pct)
{
    uint8_t i;
    uint8_t filled = (pct * BAR_SEGMENTS) / 100u;

    if (filled > BAR_SEGMENTS)
    {
        filled = BAR_SEGMENTS;
    }

    for (i = 0u; i < BAR_SEGMENTS; i++)
    {
        if (i < filled)
        {
            OLED_ShowChar(line, col + i, '#');
        }
        else
        {
            OLED_ShowChar(line, col + i, '-');
        }
    }
}

/**
 * @brief  Draw the temperature line.
 *         Line 2: "T:25.5C ########"
 */
static void TempHumi_DrawTemp(void)
{
    uint8_t col = 1u;

    /* Label */
    OLED_ShowChar(2, col++, 'T');
    OLED_ShowChar(2, col++, ':');

    /* Integer part */
    uint8_t int_part = (uint8_t)(g_temp_x10 / 10);
    OLED_ShowChar(2, col++, '0' + (int_part / 10u));
    OLED_ShowChar(2, col++, '0' + (int_part % 10u));

    /* Decimal point and fractional part */
    OLED_ShowChar(2, col++, '.');
    uint8_t frac_part = (uint8_t)(g_temp_x10 % 10);
    OLED_ShowChar(2, col++, '0' + frac_part);

    /* Unit */
    OLED_ShowChar(2, col++, 'C');

    /* Space before bar */
    OLED_ShowChar(2, col++, ' ');

    /* Calculate fill percentage: map 20.0-30.0°C → 0-100% */
    uint8_t pct;
    if (g_temp_x10 <= TEMP_MIN)
    {
        pct = 0u;
    }
    else if (g_temp_x10 >= TEMP_MAX)
    {
        pct = 100u;
    }
    else
    {
        pct = (uint8_t)(((uint32_t)(g_temp_x10 - TEMP_MIN) * 100u) / (uint32_t)(TEMP_MAX - TEMP_MIN));
    }

    /* Draw 8-segment bar starting at current column */
    TempHumi_DrawBar(2, col, pct);
}

/**
 * @brief  Draw the humidity line.
 *         Line 3: "H: 60% ########"
 */
static void TempHumi_DrawHumi(void)
{
    uint8_t col = 1u;

    /* Label */
    OLED_ShowChar(3, col++, 'H');
    OLED_ShowChar(3, col++, ':');
    OLED_ShowChar(3, col++, ' ');

    /* Value */
    OLED_ShowChar(3, col++, '0' + (g_humidity / 10u));
    OLED_ShowChar(3, col++, '0' + (g_humidity % 10u));

    /* Percent sign */
    OLED_ShowChar(3, col++, '%');

    /* Space before bar */
    OLED_ShowChar(3, col++, ' ');

    /* Calculate fill percentage: map 40-80% → 0-100% */
    uint8_t pct;
    if (g_humidity <= HUMI_MIN)
    {
        pct = 0u;
    }
    else if (g_humidity >= HUMI_MAX)
    {
        pct = 100u;
    }
    else
    {
        pct = (uint8_t)(((uint32_t)(g_humidity - HUMI_MIN) * 100u) / (uint32_t)(HUMI_MAX - HUMI_MIN));
    }

    /* Draw 8-segment bar starting at current column */
    TempHumi_DrawBar(3, col, pct);
}

/**
 * @brief  Determine comfort status string based on current temp & humidity.
 *
 * @return Pointer to a short status string suitable for line 4.
 */
static const char *TempHumi_GetStatusStr(void)
{
    uint8_t is_temp_ok  = (g_temp_x10 >= COMFORT_TEMP_LOW) && (g_temp_x10 <= COMFORT_TEMP_HIGH);
    uint8_t is_humi_ok  = (g_humidity >= COMFORT_HUMI_LOW) && (g_humidity <= COMFORT_HUMI_HIGH);

    if (is_temp_ok && is_humi_ok)
    {
        return "Comfort";
    }
    else if (g_temp_x10 > COMFORT_TEMP_HIGH)
    {
        return "Hot    ";
    }
    else if (g_temp_x10 < COMFORT_TEMP_LOW)
    {
        return "Cold   ";
    }
    else if (g_humidity > COMFORT_HUMI_HIGH)
    {
        return "Wet    ";
    }
    else /* g_humidity < COMFORT_HUMI_LOW */
    {
        return "Dry    ";
    }
}

/**
 * @brief  Draw the status line.
 *         Line 4: "State:Comfort OK"
 */
static void TempHumi_DrawStatus(void)
{
    uint8_t col = 1u;

    /* Label */
    OLED_ShowString(4, col, "State:");
    col = 6u;

    /* Status string */
    const char *status = TempHumi_GetStatusStr();
    OLED_ShowString(4, col, (char *)status);
    col = 13u;

    /* OK hint */
    OLED_ShowChar(4, col++, ' ');
    OLED_ShowChar(4, col++, 'O');
    OLED_ShowChar(4, col++, 'K');
}

/**
 * @brief  Full display redraw.
 */
static void TempHumi_Redraw(void)
{
    OLED_Clear();
    TempHumi_DrawTitle();
    TempHumi_DrawTemp();
    TempHumi_DrawHumi();
    TempHumi_DrawStatus();
}

/*==============================================================================
 * Public API
 *============================================================================*/

/**
 * @brief  Initialise the temperature & humidity monitor mode.
 *
 *         Simulates initial values, clears the display, and draws
 *         the full static screen.
 */
void TempHumi_Init(void)
{
    /* Record initial tick */
    g_last_tick = SysTick_GetTick();

    /* Simulate initial values */
    TempHumi_Simulate();

    /* Force full redraw */
    g_need_refresh = 1u;

    /* Draw the complete static display */
    TempHumi_Redraw();
}

/**
 * @brief  Temperature & humidity mode periodic loop (called every ~10 ms).
 *
 *         Responsibilities:
 *           - Update simulated values every UPDATE_MS.
 *           - Check BTN_OK to return to menu.
 *           - Redraw display when values change.
 */
void TempHumi_Loop(void)
{
    uint32_t now = SysTick_GetTick();

    /*--------------------------------------------------------------------*/
    /*  1. Update simulated values periodically                           */
    /*--------------------------------------------------------------------*/
    if ((now - g_last_tick) >= UPDATE_MS)
    {
        g_last_tick = now;

        TempHumi_Simulate();
        g_need_refresh = 1u;
    }

    /*--------------------------------------------------------------------*/
    /*  2. Handle button input                                            */
    /*--------------------------------------------------------------------*/
    if (Button_IsPressed(BTN_OK))
    {
        /* Return to main menu */
        App_SwitchMode(APP_MODE_MENU);
        return;
    }

    /*--------------------------------------------------------------------*/
    /*  3. Partial redraw if something changed                            */
    /*--------------------------------------------------------------------*/
    if (g_need_refresh)
    {
        g_need_refresh = 0u;

        /* Redraw all dynamic content */
        TempHumi_DrawTemp();
        TempHumi_DrawHumi();
        TempHumi_DrawStatus();
    }
}
