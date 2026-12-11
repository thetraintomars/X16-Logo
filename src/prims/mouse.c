/* mouse.c — MOUSEPOS, BUTTONP/BUTTON?, BUTTON, CLICKPOS (UCBLogo). Code
 * bank BANK_GRAPHICS2 (13). The first one used turns the mouse on (the
 * X16 shows its pointer). Positions are in turtle coordinates: the
 * origin in the middle of the graphics screen, y upwards. The HAL's
 * mouse_get (hal.h) does the rest. UCBLogo's BUTTONACT (run a list on
 * each click) waits for Step 9's event handlers.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank13.text" rodata = ".bank13.rodata"
#endif

#include "core/heap.h"
#include "hal/hal.h"
#include "prims/prims.h"

/* [x y] in turtle coordinates for pixel (px, py) */
static obj turtle_xy(int16_t px, int16_t py)
{
    /* fixnums only, so no GC worry; still one cons at a time */
    obj l = cons(mkfix(gfx_height() / 2 - py), NIL);
    PROTECT(l);
    l = cons(mkfix(px - gfx_width() / 2), l);
    UNPROTECT(1);
    return l;
}

/* MOUSEPOS: where the pointer is */
obj p_mousepos(void)
{
    struct hal_mouse m;
    mouse_get(&m, false);
    return turtle_xy(m.x, m.y);
}

/* CLICKPOS: where the pointer was at the last press */
obj p_clickpos(void)
{
    struct hal_mouse m;
    mouse_get(&m, false);
    return turtle_xy(m.cx, m.cy);
}

/* BUTTONP, BUTTON?: is a button held down now? */
obj p_buttonp(void)
{
    struct hal_mouse m;
    mouse_get(&m, false);
    return truth_obj(m.buttons != 0);
}

/* BUTTON: the button of the last press since the last BUTTON (1 left,
   2 right, 3 middle), or 0 */
obj p_button(void)
{
    struct hal_mouse m;
    mouse_get(&m, true);
    return mkfix(m.click);
}
