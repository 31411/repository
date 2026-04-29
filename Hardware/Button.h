#ifndef __BUTTON_H
#define __BUTTON_H

#include <stdint.h>

typedef enum {
    BTN_UP     = 0u,   // PA6
    BTN_DOWN   = 1u,   // PA2
    BTN_OK     = 2u,   // PA9 (VCC)
    BTN_BACK   = 3u,   // PB12 (VCC)
    BTN_COUNT  = 4u
} Button_Id_t;

typedef enum {
    BTN_STATE_IDLE      = 0u,
    BTN_STATE_PRESSED   = 1u,   // just pressed this cycle
    BTN_STATE_HELD      = 2u,   // held down continuously
    BTN_STATE_RELEASED  = 3u    // just released this cycle
} Button_State_t;

void Button_Init(void);
void Button_Update(void);         // call every 10ms
Button_State_t Button_GetState(Button_Id_t id);
uint8_t Button_IsPressed(Button_Id_t id);   // true for one cycle on press

#endif
