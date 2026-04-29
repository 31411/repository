#ifndef __GRAPHICS_H
#define __GRAPHICS_H

#include <stdint.h>

#define GFX_WIDTH   128u
#define GFX_HEIGHT  64u

// Framebuffer-level drawing
void GFX_DrawLine(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint8_t color);
void GFX_DrawCircle(uint8_t cx, uint8_t cy, uint8_t r, uint8_t color);
void GFX_FillCircle(uint8_t cx, uint8_t cy, uint8_t r, uint8_t color);
void GFX_Fill(uint8_t color);
void GFX_Refresh(void);

// Bitmap drawing (1bpp, MSB-first)
void GFX_DrawBitmap(uint8_t x, uint8_t y, const uint8_t *data, uint8_t w, uint8_t h, uint8_t color);

// Text at pixel coordinates
void GFX_DrawChar(uint8_t x, uint8_t y, char ch, uint8_t color);
void GFX_DrawString(uint8_t x, uint8_t y, char *str, uint8_t color);
void GFX_DrawStringCenter(uint8_t y, char *str, uint8_t color);  // horizontally centered text

#endif
