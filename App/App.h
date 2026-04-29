#ifndef __APP_H
#define __APP_H

#include <stdint.h>

/*==============================================================================
 * Application Modes
 *============================================================================*/

typedef enum {
    APP_MODE_MENU       = 0u,   /* Main menu */
    APP_MODE_CLOCK      = 1u,   /* Digital clock */
    APP_MODE_SNAKE      = 2u,   /* Snake game */
    APP_MODE_BREAKOUT   = 3u,   /* Breakout game */
    APP_MODE_TEMP_HUMI  = 4u,   /* Temperature & humidity */
    APP_MODE_SETTINGS   = 5u,   /* Settings */
    APP_MODE_COUNT      = 6u
} App_Mode_t;

/*==============================================================================
 * Application API
 *============================================================================*/

void App_Init(void);
void App_Loop(void);

/* Mode switching (called by individual modes) */
void App_SwitchMode(App_Mode_t mode);

/* Get current mode */
App_Mode_t App_GetMode(void);

#endif /* __APP_H */
