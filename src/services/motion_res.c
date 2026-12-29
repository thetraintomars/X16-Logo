/* motion_res.c — the resident part of turtle motion (see motion.h):
 * the one routine through which C reads and writes the motion table in
 * bank 5, and, on the host, the motion task itself.
 *
 * Resident because the table is in a RAM bank of its own: code in a
 * code bank can't map bank 5 without unmapping itself. mt_xfer maps it,
 * copies, and maps the caller's bank back, with interrupts off so the
 * task (x16/motion.s, in the 60 Hz interrupt) never sees half a copy and
 * C never sees half a move.
 */
#include "services/motion.h"
#include "hal/hal.h"
#if defined(HAL_HOST)
#include "sprite_motion.h"
#endif

uint32_t motion_mask;
bool mt_ready;   /* set by turtle_init once the images are in VRAM */

#if defined(HAL_X16)
/* the I flag as it was, then interrupts off; and back */
#define IRQ_SAVE()    uint8_t irq_p; __asm__ volatile("php\n pla\n sei" : "=a"(irq_p))
#define IRQ_RESTORE() __asm__ volatile("pha\n plp" : : "a"(irq_p))
#else
#define IRQ_SAVE()    ((void)0)
#define IRQ_RESTORE() ((void)0)
/* the X16 keeps these in golden RAM (x16/motion.s; ms_clicks is
   x16-kit/input's, its input_host.c's here) */
volatile uint8_t mt_on, mt_any, mt_waitonly, mt_inwait;
volatile uint8_t ev_on, ev_logo, ev_any;
#endif

#define MT ((volatile uint8_t *)MEM_WINDOW)

void mt_xfer(uint8_t i, uint16_t first, uint8_t n, uint8_t *buf, uint8_t how)
{
    /* a field's stride is MT_N; the ring and globals are plain bytes */
    uint16_t at = i == 0xFF ? first : first * MT_N + i;
    uint8_t step = i == 0xFF ? 1 : MT_N;
    IRQ_SAVE();
    uint8_t saved = mem_bank_get();
    mem_bank_set(MOTION_BANK);
    for (uint8_t k = 0; k < n; ++k, at += step) {
        if (how == MT_ZERO) {
            MT[at] = 0;
        } else if (how == MT_WRITE) {
            MT[at] = buf[k];
        } else {
            buf[k] = MT[at];
            if (how == MT_TAKE && k >= 8)
                MT[at] = 0;
        }
    }
    mem_bank_set(saved);
    IRQ_RESTORE();
}

uint8_t mt_get(uint8_t field, uint8_t i)
{
    uint8_t v;
    mt_xfer(i, field, 1, &v, MT_READ);
    return v;
}

void mt_set(uint8_t field, uint8_t i, uint8_t v) { mt_xfer(i, field, 1, &v, MT_WRITE); }

/* Every sprite placement (hal spr_set calls this): where turtle n's
   sprite is, for WHEN [touching ...]. Not before the images are out of
   bank 5 (spr_set runs at start-up first). */
__attribute__((noinline)) void spr_note(uint8_t n, int16_t x, int16_t y, bool visible)
{
    if (!mt_ready || n < 1 || n > MT_N)
        return;
    struct {
        int16_t x, y;
        uint8_t vis;
    } __attribute__((packed)) s = {x, y, visible};
    mt_xfer((uint8_t)(n - 1), SP_XL, 5, (uint8_t *)&s, MT_WRITE);
}

void mt_flags(uint8_t i, uint8_t clr, uint8_t set)
{
    IRQ_SAVE();
    uint8_t saved = mem_bank_get();
    mem_bank_set(MOTION_BANK);
    volatile uint8_t *f = &MT[MT_FLAGS * MT_N + i];
    *f = (uint8_t)((*f & ~clr) | set);
    mem_bank_set(saved);
    IRQ_RESTORE();
}

#if defined(HAL_HOST)
/* The motion task, in C for the host: exactly what x16/motion.s (and
   x16-kit/sprite's sprite_motion.S) does on the X16 each VSYNC (read
   those for the why). The host calls it
   once per tick of WAIT (hal_host.c), so tests are deterministic; the
   X16 test build moves turtles only during WAIT too (mt_waitonly). */
#define F(f, i) MT[(f) * MT_N + (i)]
#define G(g)    MT[MT_G + (g)]

static int16_t get16(uint8_t f, uint8_t i) { return (int16_t)(F(f, i) | F(f + 1, i) << 8); }

static void put16(uint8_t f, uint8_t i, int16_t v)
{
    F(f, i) = (uint8_t)v;
    F(f + 1, i) = (uint8_t)((uint16_t)v >> 8);
}

/* The moving is x16-kit/sprite's sprite_motion_frame (its C twin of
   sprite_motion.S); these are Logo's hooks (src/sprite_config.h), as
   the X16's assembler ones. Placed: where it is, for TOUCHING. */
void logo_motion_placed(uint8_t i, int16_t p, int16_t q)
{
    put16(SP_XL, i, p);
    put16(SP_YL, i, q);
}

/* moved: the trail, with the pen down */
void logo_motion_moved(uint8_t i, int16_t p, int16_t q)
{
    if (!(F(MT_FLAGS, i) & MF_PEN))
        return;
    if (!(F(MT_FLAGS, i) & MF_DOTS)) {
        F(MT_PEND, i) = 1;
        mt_any = 1;
        return;
    }
    if (++F(MT_DOTC, i) < F(MT_DOTN, i))
        return;
    F(MT_DOTC, i) = 0;
    uint8_t hd = G(G_HEAD), nx = (uint8_t)((hd + 1) & (MT_RN - 1));
    if (nx == G(G_TAIL))
        return;   /* full: this dot is dropped */
    F(RB_N, hd) = (uint8_t)(i + 1);
    F(RB_XL, hd) = (uint8_t)p;
    F(RB_XH, hd) = (uint8_t)((uint16_t)p >> 8);
    F(RB_YL, hd) = (uint8_t)q;
    F(RB_YH, hd) = (uint8_t)((uint16_t)q >> 8);
    G(G_HEAD) = nx;
    mt_any = 1;
}

/* do turtles a and b (indexes) overlap: both shown, their 16x16
   sprites' centres less than 16 pixels apart each way */
static bool touch(uint8_t a, uint8_t b)
{
    if (!F(SP_VIS, a) || !F(SP_VIS, b))
        return false;
    int16_t dx = (int16_t)(get16(SP_XL, a) - get16(SP_XL, b));
    int16_t dy = (int16_t)(get16(SP_YL, a) - get16(SP_YL, b));
    return dx > -16 && dx < 16 && dy > -16 && dy < 16;
}

/* the handlers the interrupt checks, once a frame (as x16/motion.s
   events): a condition becoming true fires it (EV_FIRE) */
static void events(void)
{
    if (ev_logo)
        ev_any = 1;   /* the Logo side looks at KEY and OVER each frame */
    if (!ev_on)
        return;
    for (int8_t h = WHEN_MAX - 1; h >= 0; --h) {
        uint8_t k = F(EV_KIND, h), a = F(EV_A, h), now;
        if (k == EVK_EVERY) {
            uint16_t c = (uint16_t)(get16(EV_CL, h) + 1);
            if (c < (uint16_t)get16(EV_NL, h)) {
                put16(EV_CL, h, (int16_t)c);
                continue;
            }
            put16(EV_CL, h, 0);
            F(EV_FIRE, h) = 1;
            ev_any = 1;
            continue;
        }
        if (k == EVK_CLICK) {
            if (ms_clicks != F(EV_CL, h)) {
                F(EV_CL, h) = ms_clicks;
                F(EV_FIRE, h) = 1;
                ev_any = 1;
            }
            continue;
        }
        if (k == EVK_TOUCH2) {
            now = touch(a, F(EV_B, h));
        } else if (k == EVK_TOUCH1) {
            now = 0;
            for (uint8_t j = 0; j < MT_N && !now; ++j)
                now = j != a && touch(a, j);
        } else if (k == EVK_EDGE) {
            now = (F(MT_FLAGS, a) & MF_STOPPED) != 0;
        } else {
            continue;   /* free, or the Logo side's */
        }
        if (now && !F(EV_ST, h)) {
            F(EV_FIRE, h) = 1;
            ev_any = 1;
        }
        F(EV_ST, h) = now;
    }
}

void motion_tick(void)
{
    if (!mt_on && !ev_on && !ev_logo)
        return;
    uint8_t saved = mem_bank_get();
    mem_bank_set(MOTION_BANK);
    sprite_motion_frame();   /* x16-kit/sprite: the moving turtles */
    events();
    mem_bank_set(saved);
}
#endif
