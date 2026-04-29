#include "Breakout_Game.h"
#include "App.h"
#include "OLED.h"
#include "Graphics.h"
#include "Button.h"
#include "SysTick.h"

/*==============================================================================
 * Constants
 *============================================================================*/

#define PADDLE_W        20u
#define PADDLE_H        4u
#define PADDLE_Y        56u

#define BALL_SIZE       4u

#define BRICK_COLS      6u
#define BRICK_ROWS      3u
#define BRICK_W         18u
#define BRICK_H         8u
#define BRICK_GAP       2u
#define BRICK_START_X   5u
#define BRICK_START_Y   8u

#define MAX_LIVES       3u
#define TOTAL_BRICKS    (BRICK_COLS * BRICK_ROWS)

#define UPDATE_MS       40u

/*==============================================================================
 * Game state
 *============================================================================*/

typedef enum {
    STATE_READY,
    STATE_PLAYING,
    STATE_GAME_OVER,
    STATE_WIN
} GameState_t;

/*==============================================================================
 * Private variables
 *============================================================================*/

static GameState_t  g_state;
static uint8_t      g_paddle_x;
static int8_t       g_ball_x;
static int8_t       g_ball_y;
static int8_t       g_ball_dx;
static int8_t       g_ball_dy;
static uint8_t      g_lives;
static uint16_t     g_score;
static uint32_t     g_last_tick;
static uint32_t     g_end_tick;
static uint8_t      g_bricks[BRICK_ROWS][BRICK_COLS];

/*==============================================================================
 * Private helpers
 *============================================================================*/

/* ---------------------------------------------------------------------------
 * Place ball centered on paddle surface
 * -------------------------------------------------------------------------*/
static void ResetBall(void)
{
    g_ball_x = (int8_t)(g_paddle_x + (PADDLE_W - BALL_SIZE) / 2u);
    g_ball_y = (int8_t)(PADDLE_Y - BALL_SIZE);
    g_ball_dx = 1;
    g_ball_dy = -1;
}

/* ---------------------------------------------------------------------------
 * Reset all bricks to alive
 * -------------------------------------------------------------------------*/
static void ResetBricks(void)
{
    uint8_t r, c;
    for (r = 0u; r < BRICK_ROWS; r++)
    {
        for (c = 0u; c < BRICK_COLS; c++)
        {
            g_bricks[r][c] = 1u;
        }
    }
}

/* ---------------------------------------------------------------------------
 * Draw the entire game scene
 * -------------------------------------------------------------------------*/
static void DrawScene(void)
{
    uint8_t r, c;
    uint16_t x, y;

    OLED_ClearBuffer();

    /* Draw bricks */
    for (r = 0u; r < BRICK_ROWS; r++)
    {
        for (c = 0u; c < BRICK_COLS; c++)
        {
            if (g_bricks[r][c])
            {
                x = BRICK_START_X + c * (BRICK_W + BRICK_GAP);
                y = BRICK_START_Y + r * (BRICK_H + BRICK_GAP);
                OLED_FillRect((uint8_t)x, (uint8_t)y, BRICK_W, BRICK_H, 1u);
            }
        }
    }

    /* Draw paddle */
    OLED_FillRect(g_paddle_x, PADDLE_Y, PADDLE_W, PADDLE_H, 1u);

    /* Draw ball */
    OLED_FillRect((uint8_t)g_ball_x, (uint8_t)g_ball_y, BALL_SIZE, BALL_SIZE, 1u);

    /* No text overlays — pure game graphics only */

    /* No text overlays — pure game graphics only */

    OLED_Refresh();
}

/* ---------------------------------------------------------------------------
 * Check if all bricks have been destroyed
 * -------------------------------------------------------------------------*/
static uint8_t CheckWin(void)
{
    uint8_t r, c;
    for (r = 0u; r < BRICK_ROWS; r++)
    {
        for (c = 0u; c < BRICK_COLS; c++)
        {
            if (g_bricks[r][c])
                return 0u;
        }
    }
    return 1u;
}

/*==============================================================================
 * Public functions
 *============================================================================*/

void Breakout_Init(void)
{
    g_paddle_x = (128u - PADDLE_W) / 2u;   /* 54 */
    g_lives = MAX_LIVES;
    g_score = 0u;
    g_last_tick = SysTick_GetTick();

    ResetBricks();
    ResetBall();
    g_state = STATE_READY;

    DrawScene();
}

void Breakout_Loop(void)
{
    uint32_t now;
    Button_State_t btn_up;
    Button_State_t btn_down;

    /* ---- Game Over / Win: show screen for 2 seconds, then return to menu ---- */
    if (g_state == STATE_GAME_OVER || g_state == STATE_WIN)
    {
        now = SysTick_GetTick();
        if ((now - g_end_tick) >= 2000u)
        {
            App_SwitchMode(APP_MODE_MENU);
        }
        return;
    }

    /* ---- READY state: ball sits on paddle, wait for BTN_OK ---- */
    if (g_state == STATE_READY)
    {
        if (Button_IsPressed(BTN_OK))
        {
            g_state = STATE_PLAYING;
            g_last_tick = SysTick_GetTick();
            /* Launch ball upward */
            g_ball_dx = 1;
            g_ball_dy = -1;
        }
        return;
    }

    /* ---- PLAYING state ---- */

    /* Handle paddle input (read every cycle for responsiveness) */
    btn_up   = Button_GetState(BTN_UP);
    btn_down = Button_GetState(BTN_DOWN);

    if (btn_up == BTN_STATE_PRESSED || btn_up == BTN_STATE_HELD)
    {
        if (g_paddle_x >= 3u)
            g_paddle_x -= 3u;
        else
            g_paddle_x = 0u;
    }
    if (btn_down == BTN_STATE_PRESSED || btn_down == BTN_STATE_HELD)
    {
        if (g_paddle_x <= (108u - 3u))
            g_paddle_x += 3u;
        else
            g_paddle_x = 108u;
    }

    /* Time-based ball update (every ~40ms) */
    now = SysTick_GetTick();
    if ((now - g_last_tick) < UPDATE_MS)
        return;

    g_last_tick = now;

    /* Move ball */
    g_ball_x += g_ball_dx;
    g_ball_y += g_ball_dy;

    /* ---- Wall collisions ---- */

    /* Left wall */
    if (g_ball_x <= 0)
    {
        g_ball_x = 0;
        g_ball_dx = 1;
    }
    /* Right wall */
    else if (g_ball_x >= (int8_t)(128 - BALL_SIZE))
    {
        g_ball_x = (int8_t)(128 - BALL_SIZE);
        g_ball_dx = -1;
    }

    /* Top wall */
    if (g_ball_y <= 0)
    {
        g_ball_y = 0;
        g_ball_dy = 1;
    }

    /* ---- Paddle collision ---- */
    if (g_ball_dy > 0) /* ball moving downward */
    {
        uint8_t ball_right  = (uint8_t)g_ball_x + BALL_SIZE;
        uint8_t ball_bottom = (uint8_t)g_ball_y + BALL_SIZE;
        uint8_t paddle_right = g_paddle_x + PADDLE_W;

        if (ball_bottom >= PADDLE_Y &&
            (uint8_t)g_ball_x < paddle_right &&
            ball_right > g_paddle_x)
        {
            /* Bounce off paddle and sit on top */
            g_ball_y = (int8_t)(PADDLE_Y - BALL_SIZE);
            g_ball_dy = -1;
        }
    }

    /* ---- Brick collisions ---- */
    {
        uint8_t br, bc;
        int8_t brick_x, brick_y;
        uint8_t ball_right  = (uint8_t)g_ball_x + BALL_SIZE;
        uint8_t ball_bottom = (uint8_t)g_ball_y + BALL_SIZE;

        for (br = 0u; br < BRICK_ROWS; br++)
        {
            for (bc = 0u; bc < BRICK_COLS; bc++)
            {
                if (g_bricks[br][bc] == 0u)
                    continue;

                brick_x = (int8_t)(BRICK_START_X + bc * (BRICK_W + BRICK_GAP));
                brick_y = (int8_t)(BRICK_START_Y + br * (BRICK_H + BRICK_GAP));

                /* AABB collision test */
                if (ball_bottom > (uint8_t)brick_y &&
                    (uint8_t)g_ball_y < (uint8_t)(brick_y + BRICK_H) &&
                    ball_right > (uint8_t)brick_x &&
                    (uint8_t)g_ball_x < (uint8_t)(brick_x + BRICK_W))
                {
                    /* Remove brick and score */
                    g_bricks[br][bc] = 0u;
                    g_score++;

                    /* Reverse vertical direction */
                    g_ball_dy = -g_ball_dy;

                    goto brick_done;
                }
            }
        }
    }
    brick_done:;

    /* ---- Ball falls below screen: lose a life ---- */
    if (g_ball_y >= 64)
    {
        g_lives--;

        if (g_lives == 0u)
        {
            /* GAME OVER */
            g_state = STATE_GAME_OVER;
            g_end_tick = SysTick_GetTick();

            OLED_ClearBuffer();
            OLED_Refresh();
            return;
        }
        else
        {
            /* Reset ball to paddle, return to READY state */
            ResetBall();
            g_state = STATE_READY;
        }
    }

    /* ---- Win condition ---- */
    if (CheckWin())
    {
        g_state = STATE_WIN;
        g_end_tick = SysTick_GetTick();

        OLED_ClearBuffer();
        OLED_Refresh();
        return;
    }

    /* ---- Redraw ---- */
    DrawScene();
}
