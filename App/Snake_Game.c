#include "Snake_Game.h"
#include "App.h"
#include "OLED.h"
#include "Graphics.h"
#include "Button.h"
#include "SysTick.h"
#include <stdlib.h>

/*==============================================================================
 * Constants
 *============================================================================*/

#define GRID_W          16u     /* 128 / 8 */
#define GRID_H          8u      /*  64 / 8 */
#define CELL_SIZE       8u
#define MAX_SNAKE_LEN   128u
#define MOVE_INTERVAL   300u    /* milliseconds between moves */

/*==============================================================================
 * Direction
 *============================================================================*/

typedef enum {
    DIR_RIGHT = 0u,
    DIR_UP    = 1u,
    DIR_LEFT  = 2u,
    DIR_DOWN  = 3u
} Dir_t;

/*==============================================================================
 * Position
 *============================================================================*/

typedef struct {
    uint8_t x;
    uint8_t y;
} Pos_t;

/*==============================================================================
 * Private variables
 *============================================================================*/

static Pos_t    g_snake[MAX_SNAKE_LEN];
static uint8_t  g_length;
static Dir_t    g_dir;
static uint8_t  g_food_x;
static uint8_t  g_food_y;
static uint32_t g_last_move_tick;
static uint8_t  g_game_over;
static uint32_t g_game_over_tick;
static uint8_t  g_seeded;

/*==============================================================================
 * Private helpers
 *============================================================================*/

/* ---------------------------------------------------------------------------
 * Place food at a random cell that is not occupied by the snake.
 * -------------------------------------------------------------------------*/
static void PlaceFood(void)
{
    uint8_t x, y, overlap, attempts;

    /* Try up to 200 times to find an empty cell */
    for (attempts = 0u; attempts < 200u; attempts++)
    {
        x = (uint8_t)(rand() % GRID_W);
        y = (uint8_t)(rand() % GRID_H);

        overlap = 0u;
        for (uint8_t i = 0u; i < g_length; i++)
        {
            if (g_snake[i].x == x && g_snake[i].y == y)
            {
                overlap = 1u;
                break;
            }
        }

        if (overlap == 0u)
        {
            g_food_x = x;
            g_food_y = y;
            return;
        }
    }

    /* Fallback: scan linearly for first free cell */
    for (y = 0u; y < GRID_H; y++)
    {
        for (x = 0u; x < GRID_W; x++)
        {
            overlap = 0u;
            for (uint8_t i = 0u; i < g_length; i++)
            {
                if (g_snake[i].x == x && g_snake[i].y == y)
                {
                    overlap = 1u;
                    break;
                }
            }
            if (overlap == 0u)
            {
                g_food_x = x;
                g_food_y = y;
                return;
            }
        }
    }

    /* Board is full – should never happen with max length < total cells */
    g_food_x = 0u;
    g_food_y = 0u;
}

/* ---------------------------------------------------------------------------
 * Draw one grid cell (filled or empty)
 * -------------------------------------------------------------------------*/
static void DrawCell(uint8_t gx, uint8_t gy, uint8_t fill)
{
    uint8_t px = gx * CELL_SIZE;
    uint8_t py = gy * CELL_SIZE;
    OLED_FillRect(px, py, CELL_SIZE, CELL_SIZE, fill);
}

/* ---------------------------------------------------------------------------
 * Draw the entire scene
 * -------------------------------------------------------------------------*/
static void DrawScene(void)
{
    uint8_t i;

    OLED_ClearBuffer();

    /* Border outline */
    OLED_DrawRect(0u, 0u, 128u, 64u, 1u);

    /* Draw food */
    DrawCell(g_food_x, g_food_y, 1u);

    /* Draw snake body */
    for (i = 0u; i < g_length; i++)
    {
        /* Head gets a brighter fill; body normal fill */
        if (i == 0u)
            OLED_FillRect(g_snake[i].x * CELL_SIZE, g_snake[i].y * CELL_SIZE,
                          CELL_SIZE, CELL_SIZE, 1u);
        else
            DrawCell(g_snake[i].x, g_snake[i].y, 1u);
    }

    /* No text overlay — pure game graphics only */
    // (score display removed per user request)

    OLED_Refresh();
}

/* ---------------------------------------------------------------------------
 * Check if position (x,y) collides with any snake segment
 * -------------------------------------------------------------------------*/
static uint8_t SelfCollision(uint8_t x, uint8_t y)
{
    /* Start from index 1 to skip the head itself */
    for (uint8_t i = 1u; i < g_length; i++)
    {
        if (g_snake[i].x == x && g_snake[i].y == y)
            return 1u;
    }
    return 0u;
}

/*==============================================================================
 * Public functions
 *============================================================================*/

void Snake_Init(void)
{
    /* Seed RNG once */
    if (g_seeded == 0u)
    {
        srand(SysTick_GetTick() % 100u);
        g_seeded = 1u;
    }

    /* Initial snake: 3 segments, moving RIGHT */
    g_snake[0u].x = 7u;  g_snake[0u].y = 4u;
    g_snake[1u].x = 6u;  g_snake[1u].y = 4u;
    g_snake[2u].x = 5u;  g_snake[2u].y = 4u;
    g_length = 3u;

    g_dir = DIR_RIGHT;
    g_game_over = 0u;
    g_last_move_tick = SysTick_GetTick();

    PlaceFood();
    DrawScene();
}

void Snake_Loop(void)
{
    uint32_t now;

    /* ---- Game Over state: show screen for 2 seconds, then exit ---- */
    if (g_game_over != 0u)
    {
        now = SysTick_GetTick();
        if ((now - g_game_over_tick) >= 2000u)
        {
            App_SwitchMode(APP_MODE_MENU);
        }
        return;
    }

    /* ---- Read button input (relative rotation) ---- */
    /* UP = counter-clockwise: RIGHT→UP→LEFT→DOWN→RIGHT */
    if (Button_IsPressed(BTN_UP))
    {
        g_dir = (Dir_t)((g_dir + 1u) % 4u);
    }
    /* DOWN = clockwise: RIGHT→DOWN→LEFT→UP→RIGHT */
    if (Button_IsPressed(BTN_DOWN))
    {
        g_dir = (Dir_t)((g_dir + 3u) % 4u);
    }

    /* ---- Time-based movement ---- */
    now = SysTick_GetTick();
    if ((now - g_last_move_tick) < MOVE_INTERVAL)
        return;

    g_last_move_tick = now;

    /* Calculate new head position */
    uint8_t head_x = g_snake[0u].x;
    uint8_t head_y = g_snake[0u].y;

    switch (g_dir)
    {
        case DIR_RIGHT: head_x++; break;
        case DIR_LEFT:  head_x--; break;
        case DIR_UP:    head_y--; break;
        case DIR_DOWN:  head_y++; break;
        default:        break;
    }

    /* ---- Wall wrapping (snake passes through walls) ---- */
    /* uint8_t underflow from 0→255 means head wraps past left/top edge */
    if (head_x >= GRID_W)
    {
        head_x = (head_x == 0xFF) ? (GRID_W - 1u) : 0u;
    }
    if (head_y >= GRID_H)
    {
        head_y = (head_y == 0xFF) ? (GRID_H - 1u) : 0u;
    }

    /* ---- Self-collision ---- */
    if (SelfCollision(head_x, head_y))
    {
        g_game_over = 1u;
        g_game_over_tick = SysTick_GetTick();

        /* Draw game-over border only — no text */
        OLED_ClearBuffer();
        OLED_DrawRect(0u, 0u, 128u, 64u, 1u);
        OLED_Refresh();
        return;
    }

    /* ---- Move snake: shift body and insert new head ---- */
    /* Shift body segments forward (tail moves toward head) */
    for (uint8_t i = g_length; i > 0u; i--)
    {
        g_snake[i] = g_snake[i - 1u];
    }
    g_snake[0u].x = head_x;
    g_snake[0u].y = head_y;

    /* ---- Check food collision ---- */
    if (head_x == g_food_x && head_y == g_food_y)
    {
        /* Grow snake: we already shifted, so length increases by 1
         * The tail segment is duplicated at position [g_length] which is
         * fine — it will be removed next move unless we grow.
         * Actually we already moved all segments forward, so the tail
         * is now at index g_length (old tail at g_length-1 was copied
         * to g_length). Increase length to keep that extra segment. */
        g_length++;
        if (g_length < MAX_SNAKE_LEN)
        {
            PlaceFood();
        }
    }

    /* ---- Redraw ---- */
    DrawScene();
}
