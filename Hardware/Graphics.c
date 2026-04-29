#include "Graphics.h"
#include "OLED.h"
#include "OLED_Font.h"
#include <string.h>

/* ------------------------------------------------------------------ */
/*  GFX_DrawLine — Bresenham line algorithm (all octants)             */
/* ------------------------------------------------------------------ */
void GFX_DrawLine(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1, uint8_t color)
{
    int16_t dx = (x1 >= x0) ? (int16_t)(x1 - x0) : (int16_t)(x0 - x1);
    int16_t dy = (y1 >= y0) ? (int16_t)(y1 - y0) : (int16_t)(y0 - y1);
    int16_t sx = (x0 < x1) ? 1 : -1;
    int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t err = dx - dy;

    while (1)
    {
        OLED_DrawPixel(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        int16_t e2 = 2 * err;
        if (e2 > -dy)
        {
            err -= dy;
            x0 += sx;
        }
        if (e2 < dx)
        {
            err += dx;
            y0 += sy;
        }
    }
}

/* ------------------------------------------------------------------ */
/*  GFX_DrawCircle — Midpoint circle algorithm                        */
/* ------------------------------------------------------------------ */
void GFX_DrawCircle(uint8_t cx, uint8_t cy, uint8_t r, uint8_t color)
{
    int16_t x = 0;
    int16_t y = r;
    int16_t d = 1 - (int16_t)r;

    while (x <= y)
    {
        OLED_DrawPixel(cx + x, cy + y, color);
        OLED_DrawPixel(cx - x, cy + y, color);
        OLED_DrawPixel(cx + x, cy - y, color);
        OLED_DrawPixel(cx - x, cy - y, color);
        OLED_DrawPixel(cx + y, cy + x, color);
        OLED_DrawPixel(cx - y, cy + x, color);
        OLED_DrawPixel(cx + y, cy - x, color);
        OLED_DrawPixel(cx - y, cy - x, color);

        if (d < 0)
        {
            d += 2 * x + 3;
        }
        else
        {
            d += 2 * (x - y) + 5;
            y--;
        }
        x++;
    }
}

/* ------------------------------------------------------------------ */
/*  GFX_FillCircle — Filled circle via horizontal spans               */
/* ------------------------------------------------------------------ */
void GFX_FillCircle(uint8_t cx, uint8_t cy, uint8_t r, uint8_t color)
{
    int16_t x = 0;
    int16_t y = r;
    int16_t d = 1 - (int16_t)r;

    while (x <= y)
    {
        /* Draw horizontal lines between the symmetric x points */
        GFX_DrawLine(cx - x, cy + y, cx + x, cy + y, color);
        GFX_DrawLine(cx - x, cy - y, cx + x, cy - y, color);
        GFX_DrawLine(cx - y, cy + x, cx + y, cy + x, color);
        GFX_DrawLine(cx - y, cy - x, cx + y, cy - x, color);

        if (d < 0)
        {
            d += 2 * x + 3;
        }
        else
        {
            d += 2 * (x - y) + 5;
            y--;
        }
        x++;
    }
}

/* ------------------------------------------------------------------ */
/*  GFX_Fill — Fill entire framebuffer with a solid colour            */
/* ------------------------------------------------------------------ */
void GFX_Fill(uint8_t color)
{
    OLED_FillRect(0, 0, GFX_WIDTH, GFX_HEIGHT, color);
}

/* ------------------------------------------------------------------ */
/*  GFX_Refresh — Flush local framebuffer to the display              */
/* ------------------------------------------------------------------ */
void GFX_Refresh(void)
{
    OLED_Refresh();
}

/* ------------------------------------------------------------------ */
/*  GFX_DrawBitmap — 1bpp bitmap (SSD1306 page-layout: MSB = top)     */
/*                                                                     */
/*  Each byte is a vertical column of 8 pixels.  The data is arranged  */
/*  as (pages) rows of (w) bytes:                                      */
/*      page 0: bytes [0 .. w-1]         — rows y .. y+7               */
/*      page 1: bytes [w .. 2*w-1]       — rows y+8 .. y+15            */
/*      ...                                                             */
/*  MSB of each byte is the topmost pixel in that 8-row page.          */
/* ------------------------------------------------------------------ */
void GFX_DrawBitmap(uint8_t x, uint8_t y, const uint8_t *data, uint8_t w, uint8_t h, uint8_t color)
{
    uint8_t pages = (h + 7) / 8;                 /* number of 8-row pages */

    for (uint8_t p = 0; p < pages; p++)
    {
        for (uint8_t col = 0; col < w; col++)
        {
            uint8_t byte = data[p * w + col];

            for (uint8_t b = 0; b < 8; b++)
            {
                if (byte & (0x80 >> b))           /* MSB-first bit check */
                {
                    uint16_t py = y + (uint16_t)p * 8 + b;
                    if (py >= y + h) break;       /* don't exceed actual height */
                    OLED_DrawPixel(x + col, (uint8_t)py, color);
                }
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/*  GFX_DrawChar — 8x16 font character at pixel coordinates           */
/*                                                                     */
/*  Font table: OLED_F8x16[char_idx][16]                               */
/*    bytes [0..7]  = upper half  (rows 0-7)                          */
/*    bytes [8..15] = lower half  (rows 8-15)                         */
/*  Each byte is a vertical column; MSB = topmost pixel.               */
/* ------------------------------------------------------------------ */
void GFX_DrawChar(uint8_t x, uint8_t y, char ch, uint8_t color)
{
    uint8_t idx = (uint8_t)(ch - ' ');

    for (uint8_t col = 0; col < 8; col++)
    {
        uint8_t upper = OLED_F8x16[idx][col];       /* rows y .. y+7 */
        uint8_t lower = OLED_F8x16[idx][col + 8];   /* rows y+8 .. y+15 */

        for (uint8_t b = 0; b < 8; b++)
        {
            if (upper & (0x80 >> b))
                OLED_DrawPixel(x + col, y + b, color);

            if (lower & (0x80 >> b))
                OLED_DrawPixel(x + col, y + 8 + b, color);
        }
    }
}

/* ------------------------------------------------------------------ */
/*  GFX_DrawString — Character string at pixel coordinates            */
/* ------------------------------------------------------------------ */
void GFX_DrawString(uint8_t x, uint8_t y, char *str, uint8_t color)
{
    while (*str)
    {
        GFX_DrawChar(x, y, *str, color);
        x += 8;                 /* advance to next character position */
        str++;
    }
}

/* ------------------------------------------------------------------ */
/*  GFX_DrawStringCenter — Horizontally centred text at row y         */
/* ------------------------------------------------------------------ */
void GFX_DrawStringCenter(uint8_t y, char *str, uint8_t color)
{
    uint8_t len = (uint8_t)strlen(str);
    uint8_t x   = (GFX_WIDTH - len * 8) / 2;
    GFX_DrawString(x, y, str, color);
}
