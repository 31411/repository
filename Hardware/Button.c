/**
 * @file    Button.c
 * @brief   Debounced button driver for STM32F103C8T6.
 *          Three active-low buttons on PA6 (UP), PA2 (DOWN), PA4 (OK).
 *          Debounce window: 30ms (3 samples @ 10ms).
 *          Internal pull-up enabled, external pull-up assumed.
 */

#include "Button.h"
#include "stm32f10x.h"

/* ------------------------------------------------------------------ */
/*  Constants                                                         */
/* ------------------------------------------------------------------ */

#define BTN_DEBOUNCE_THRESHOLD  3u      /* 3 consecutive samples to confirm */

#define BTN_PIN_UP              GPIO_Pin_6
#define BTN_PIN_DOWN            GPIO_Pin_2
#define BTN_PIN_OK              GPIO_Pin_9
#define BTN_PIN_BACK            GPIO_Pin_12
#define BTN_ALL_PINS            (GPIO_Pin_6 | GPIO_Pin_2 | GPIO_Pin_9)
#define BTN_ALL_PINS_B          (GPIO_Pin_12)

/* ------------------------------------------------------------------ */
/*  Per-button context                                                */
/* ------------------------------------------------------------------ */

typedef struct {
    uint8_t         sample_count;       /* consecutive active samples */
    uint8_t         release_count;      /* consecutive inactive samples */
    uint8_t         debounced;          /* 0 = released, 1 = pressed (debounced) */
    Button_State_t  state;              /* finite-state-machine output state */
} Button_Ctx;

static Button_Ctx   s_ctx[BTN_COUNT];

/* ------------------------------------------------------------------ */
/*  Pin mapping                                                        */
/* ------------------------------------------------------------------ */

static const uint16_t s_pin_map[BTN_COUNT] = {
    [BTN_UP]   = BTN_PIN_UP,
    [BTN_DOWN] = BTN_PIN_DOWN,
    [BTN_OK]   = BTN_PIN_OK,
    [BTN_BACK] = BTN_PIN_BACK,
};

/* GPIO port for each button */
static GPIO_TypeDef * const s_port_map[BTN_COUNT] = {
    [BTN_UP]   = GPIOA,
    [BTN_DOWN] = GPIOA,
    [BTN_OK]   = GPIOA,
    [BTN_BACK] = GPIOB,
};

/* ------------------------------------------------------------------ */
/*  Helper: read raw pin (returns 1 = pressed)                        */
/*  PA pins: active-low  (pull-up,  pressed = GND  = Bit_RESET)       */
/*  PB12:    active-high (pull-down, pressed = VCC = Bit_SET)         */
/* ------------------------------------------------------------------ */

static inline uint8_t read_pin_raw(Button_Id_t id)
{
    GPIO_TypeDef *port = s_port_map[id];
    uint16_t       pin  = s_pin_map[id];
    BitAction      bit  = GPIO_ReadInputDataBit(port, pin);

    /* OK (PA9) and BACK (PB12) are active-high (VCC);
       UP (PA6) and DOWN (PA2) are active-low (GND) */
    if (id == BTN_OK || id == BTN_BACK)
    {
        return (bit == Bit_SET) ? 1u : 0u;
    }
    else
    {
        return (bit == Bit_RESET) ? 1u : 0u;
    }
}

/* ------------------------------------------------------------------ */
/*  Initialisation                                                     */
/* ------------------------------------------------------------------ */

void Button_Init(void)
{
    GPIO_InitTypeDef gpio;

    /* Enable GPIOA and GPIOB clocks */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    /* Configure PA6, PA2 as inputs with internal pull-up (GND buttons) */
    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin   = BTN_PIN_UP | BTN_PIN_DOWN;
    gpio.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &gpio);

    /* Configure PA9 as input with internal pull-down (VCC button = active high) */
    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin   = BTN_PIN_OK;
    gpio.GPIO_Mode  = GPIO_Mode_IPD;
    GPIO_Init(GPIOA, &gpio);

    /* Configure PB12 as input with internal pull-DOWN (button to VCC = active HIGH) */
    GPIO_StructInit(&gpio);
    gpio.GPIO_Pin   = BTN_ALL_PINS_B;
    gpio.GPIO_Mode  = GPIO_Mode_IPD;
    GPIO_Init(GPIOB, &gpio);

    /* Clear context */
    for (uint8_t i = 0u; i < BTN_COUNT; i++)
    {
        s_ctx[i].sample_count   = 0u;
        s_ctx[i].release_count  = 0u;
        s_ctx[i].debounced      = 0u;
        s_ctx[i].state          = BTN_STATE_IDLE;
    }
}

/* ------------------------------------------------------------------ */
/*  Update – call every 10 ms                                         */
/* ------------------------------------------------------------------ */

void Button_Update(void)
{
    for (uint8_t i = 0u; i < BTN_COUNT; i++)
    {
        Button_Ctx *ctx = &s_ctx[i];
        uint8_t raw     = read_pin_raw((Button_Id_t)i);
        uint8_t prev    = ctx->debounced;

        /* ---- debounce ---- */
        if (raw)
        {
            /* pin is active (pressed low) */
            ctx->sample_count++;
            ctx->release_count = 0u;

            if (ctx->sample_count >= BTN_DEBOUNCE_THRESHOLD)
            {
                ctx->debounced = 1u;
            }
        }
        else
        {
            /* pin is inactive (released high) */
            ctx->release_count++;
            ctx->sample_count = 0u;

            if (ctx->release_count >= BTN_DEBOUNCE_THRESHOLD)
            {
                ctx->debounced = 0u;
            }
        }

        /* ---- state machine transitions ---- */
        uint8_t cur = ctx->debounced;

        if (cur && !prev)
        {
            /* 0 -> 1 : just pressed */
            ctx->state = BTN_STATE_PRESSED;
        }
        else if (!cur && prev)
        {
            /* 1 -> 0 : just released */
            ctx->state = BTN_STATE_RELEASED;
        }
        else if (cur && prev)
        {
            /* 1 -> 1 : held */
            ctx->state = BTN_STATE_HELD;
        }
        else
        {
            /* 0 -> 0 : idle */
            ctx->state = BTN_STATE_IDLE;
        }
    }
}

/* ------------------------------------------------------------------ */
/*  Public API                                                         */
/* ------------------------------------------------------------------ */

Button_State_t Button_GetState(Button_Id_t id)
{
    if (id >= BTN_COUNT)
        return BTN_STATE_IDLE;

    return s_ctx[id].state;
}

uint8_t Button_IsPressed(Button_Id_t id)
{
    if (id >= BTN_COUNT)
        return 0u;

    return (s_ctx[id].state == BTN_STATE_PRESSED) ? 1u : 0u;
}
