#ifndef __OLED_FONT_H
#define __OLED_FONT_H

#include <stdint.h>

/* OLED font table: 8x16 pixels per character, ASCII 0x20-0x7E (95 chars)
   Defined in Hardware/OLED.c */
extern const uint8_t OLED_F8x16[][16];

#endif /* __OLED_FONT_H */
