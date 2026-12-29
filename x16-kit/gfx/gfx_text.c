/* gfx_text.c — text drawn on the bitmap, with GFX_FILL: gfx_text
   (gfx.h), in the X16's own 8x8 ISO-8859-15 font (font_iso.inc, from the
   X16 ROM, public domain), in GFX_TEXT_BANK (default GFX_FILL_BANK) with
   the fill helpers it draws with. Part of x16-kit (MIT licence; see
   README.md). From X16 Logo's prims/fill.c (LABEL). */
#include "gfx_place.h"
#if defined(GFX_FILL)
#if defined(__mos__) && defined(GFX_TEXT_BANK)
GFX_PLACE(GFX_TEXT_BANK)
#elif defined(__mos__) && defined(GFX_FILL_BANK)
GFX_PLACE(GFX_FILL_BANK)
#endif

#include "gfx.h"

#include "font_iso.inc"

/* the 8 rows of character c's glyph, or 0 if the font has none */
static const uint8_t *glyph(uint8_t c)
{
    if (c >= 32 && c < 127)
        return font_ascii[c - 32];
    if (c >= 160)
        return font_latin[c - 160];
    return 0;
}

void gfx_text(int16_t x, int16_t y, const char *s, uint8_t n, uint8_t pen)
{
    for (uint8_t i = 0; i < n; ++i, x += 8) {
        const uint8_t *g = glyph((uint8_t)s[i]);
        if (!g)
            continue;
        for (uint8_t row = 0; row < 8; ++row) {
            uint8_t bits = g[row];
            int16_t py = (int16_t)(y - 7 + row); /* the bottom row at y */
            for (int8_t b = 7; b >= 0; --b) {
                if (!(bits & (1u << b)))
                    continue;
                int16_t l = (int16_t)(x + 7 - b), r = l; /* a run of set bits */
                while (b > 0 && (bits & (1u << (b - 1)))) {
                    --b;
                    ++r;
                }
                gfx_span(l, r, py, pen);
            }
        }
    }
}
#endif
