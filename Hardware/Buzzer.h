#ifndef __BUZZER_H
#define __BUZZER_H

#include <stdint.h>

void Buzzer_Init(void);
void Buzzer_On(uint16_t frequency_hz);  // Start PWM at given frequency
void Buzzer_Off(void);
void Buzzer_Beep(uint16_t frequency_hz, uint16_t duration_ms);  // blocking beep

#endif
