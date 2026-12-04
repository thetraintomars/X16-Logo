/* gfx.c — VERA bitmap drawing and the turtle sprite (X16).
 *
 * Step 1: straightforward per-pixel writes and software Bresenham.
 * Step 4 replaces gfx_line with the VERA FX line helper.
 */
#include "hal/hal.h"
#include "vera.h"

static inline uint32_t pixel_addr(uint16_t x, uint8_t y)
{
    /* y*320 = y*256 + y*64 */
    return VRAM_BITMAP + ((uint32_t)y << 8) + ((uint16_t)y << 6) + x;
}

void gfx_clear(uint8_t color)
{
    vera_addr0(VRAM_BITMAP, VERA_INC_1);
    /* 320*240 = 76800 = 300 * 256 */
    for (uint16_t row = 0; row < 300; ++row) {
        uint8_t i = 0;
        do {
            VERA.data0 = color;
        } while (++i);
    }
}

void gfx_plot(int16_t x, int16_t y, uint8_t color)
{
    if ((uint16_t)x >= GFX_WIDTH || (uint16_t)y >= GFX_HEIGHT)
        return;
    vera_addr0(pixel_addr((uint16_t)x, (uint8_t)y), VERA_INC_0);
    VERA.data0 = color;
}

void gfx_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t color)
{
    int16_t dx = x1 > x0 ? x1 - x0 : x0 - x1;
    int16_t dy = y1 > y0 ? y0 - y1 : y1 - y0;   /* negative */
    int8_t sx = x0 < x1 ? 1 : -1;
    int8_t sy = y0 < y1 ? 1 : -1;
    int16_t err = dx + dy;

    for (;;) {
        gfx_plot(x0, y0, color);
        if (x0 == x1 && y0 == y1)
            break;
        int16_t e2 = err * 2;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

/* ---- turtle sprite --------------------------------------------------- */

#define TURTLE_SPRITE 0

/* 16x16 arrow pointing up; '#' = body colour, '+' = outline, '.' = clear */
static const char turtle_img[16][17] = {
    ".......++.......",
    "......+##+......",
    "......+##+......",
    ".....+####+.....",
    ".....+####+.....",
    "....+######+....",
    "....+######+....",
    "...+########+...",
    "...+########+...",
    "..+##########+..",
    "..+##########+..",
    ".+############+.",
    ".+#####++#####+.",
    "+#####+..+#####+",
    "+####+....+####+",
    "+++++......+++++",
};

static bool spr_visible;

static void spr_write_attr(int16_t x, int16_t y)
{
    uint16_t sx = (uint16_t)(x - 8) & 0x3FF;
    uint16_t sy = (uint16_t)(y - 8) & 0x3FF;
    vera_addr0(VRAM_SPRATTR + TURTLE_SPRITE * 8, VERA_INC_1);
    VERA.data0 = (uint8_t)(VRAM_TURTLE >> 5);                 /* addr 12:5   */
    VERA.data0 = 0x80 | (uint8_t)((VRAM_TURTLE >> 13) & 0x0F); /* 8bpp, 16:13 */
    VERA.data0 = (uint8_t)sx;
    VERA.data0 = (uint8_t)(sx >> 8);
    VERA.data0 = (uint8_t)sy;
    VERA.data0 = (uint8_t)(sy >> 8);
    VERA.data0 = spr_visible ? (3 << 2) : 0;   /* z-depth 3 = in front */
    VERA.data0 = (1 << 6) | (1 << 4);          /* 16x16, palette offset 0 */
}

static int16_t spr_x = GFX_WIDTH / 2, spr_y = GFX_HEIGHT / 2;

void spr_init_x16(void)
{
    vera_addr0(VRAM_TURTLE, VERA_INC_1);
    for (uint8_t r = 0; r < 16; ++r)
        for (uint8_t c = 0; c < 16; ++c) {
            char p = turtle_img[r][c];
            VERA.data0 = p == '#' ? 5 /* green */ : p == '+' ? 1 /* white */ : 0;
        }
    spr_visible = false;
    spr_write_attr(spr_x, spr_y);
    vera_sprites_enable(1);
}

void spr_shutdown_x16(void)
{
    spr_visible = false;
    spr_write_attr(spr_x, spr_y);
    vera_sprites_enable(0);
}

void spr_show(bool visible)
{
    spr_visible = visible;
    spr_write_attr(spr_x, spr_y);
}

void spr_move(int16_t x, int16_t y)
{
    spr_x = x;
    spr_y = y;
    spr_write_attr(x, y);
}
