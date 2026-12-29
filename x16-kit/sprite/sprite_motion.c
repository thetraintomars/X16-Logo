/* sprite_motion.c — sprites that move by themselves (sprite_motion.h):
   the table read and written from C, with interrupts off so the task
   never sees half a change, mapping its RAM bank if it has one; and on
   a PC, the task itself in C, step for step as sprite_motion.S (a test
   calls sprite_motion_frame once a frame). Part of x16-kit (MIT
   licence; see README.md).

   Settings beyond the task's (sprite_place.h): SPRITE_MOTION_BANK (the
   table in that RAM bank; the functions here must then be resident),
   SPRITE_MOTION_C_BANK (this file's code bank),
   and on a PC the hooks SPRITE_MOTION_PLACED_C(i, px, py) and
   SPRITE_MOTION_MOVED_C(i, px, py) (the assembler hooks' twins) and
   SPRITE_MOTION_PUT_C(n, px, py) (the sprite placed; default
   sprite_move less the offset). */
#include "sprite_motion.h"
#include "sprite.h"

/* SPRITE_MOTION_C_BANK: this file in that code bank (the table with it,
   SPRITE_MOTION_DATA_SECTION in the same bank, so no mapping) */
#if defined(__mos__) && defined(SPRITE_MOTION_C_BANK)
#define SM_STR_(x) #x
#define SM_STR(x) SM_STR_(x)
#define SM_PRAGMA_(b) _Pragma(SM_STR(clang section text = SM_STR(.bank##b.text) rodata = SM_STR(.bank##b.rodata)))
#define SM_PLACE(b) SM_PRAGMA_(b)
SM_PLACE(SPRITE_MOTION_C_BANK)
#endif

/* the API's functions are called from many places: kept whole (a
   program building with LTO would otherwise copy each into each) */
#define SM_API __attribute__((noinline))

#if defined(SPRITE_MOTION_TABLE)
#define SM ((volatile uint8_t *)(SPRITE_MOTION_TABLE))
#else
#if defined(__mos__)
extern volatile uint8_t sprite_motion_table[]; /* sprite_motion.S */
#else
static volatile uint8_t sprite_motion_table[SPRITE_MOTION_SIZE];
#endif
#define SM sprite_motion_table
#endif
#if defined(SPRITE_MOTION_GLOBALS)
#define GP ((volatile uint8_t *)(SPRITE_MOTION_GLOBALS))
#else
#define GP (SM + SPRITE_MOTION_G_OFFSET)
#endif
#if !defined(__mos__) && !defined(SPRITE_MOTION_ON)
volatile uint8_t sprite_motion_on;
#endif
#define N SPRITE_MOTION_N
#define F(f, i) SM[(f) * N + (i)]

#if defined(__mos__)
#if !defined(RAM_BANK)
#define RAM_BANK (*(volatile uint8_t *)0x00)
#endif
/* the I flag as it was, then interrupts off; and back */
#define IRQ_SAVE()    uint8_t irq_p; __asm__ volatile("php\n pla\n sei" : "=a"(irq_p))
#define IRQ_RESTORE() __asm__ volatile("pha\n plp" : : "a"(irq_p))
#else
#define IRQ_SAVE()    ((void)0)
#define IRQ_RESTORE() ((void)0)
#endif
#if defined(SPRITE_MOTION_BANK) && defined(__mos__)
#define MAP()   uint8_t saved_bank = RAM_BANK; RAM_BANK = SPRITE_MOTION_BANK
#define UNMAP() RAM_BANK = saved_bank
#else
#define MAP()   ((void)0)
#define UNMAP() ((void)0)
#endif

/* n bytes of a slot's field from f on (bytes f, f+1 ... as one number,
   low first), to or from v */
static void get(uint8_t i, uint8_t f, uint8_t n, int32_t *v)
{
    uint32_t r = 0;
    for (uint8_t k = n; k-- > 0;)
        r = r << 8 | F(f + k, i);
    if (n < 4 && (r & (1UL << (8 * n - 1))))
        r |= ~0UL << (8 * n); /* sign-extended */
    *v = (int32_t)r;
}
static void put(uint8_t i, uint8_t f, uint8_t n, int32_t v)
{
    for (uint8_t k = 0; k < n; k++)
        F(f + k, i) = (uint8_t)((uint32_t)v >> (8 * k));
}
static int16_t g16(uint8_t k) { return (int16_t)(GP[k] | GP[k + 1] << 8); }
static void p16(uint8_t k, int16_t v)
{
    GP[k] = (uint8_t)v;
    GP[k + 1] = (uint8_t)((uint16_t)v >> 8);
}

/* the pixel of a position (as the task: rounded, then the origin) */
static int16_t pix_x(int32_t x) { return (int16_t)(((x + 0x8000) >> 16) + g16(4)); }
static int16_t pix_y(int32_t y)
{
#if defined(SPRITE_MOTION_Y_UP)
    return (int16_t)(g16(6) - ((y + 0x8000) >> 16));
#else
    return (int16_t)(((y + 0x8000) >> 16) + g16(6));
#endif
}

SM_API void sprite_motion_init(void)
{
    IRQ_SAVE();
    MAP();
    for (uint16_t k = 0; k < SPRITE_MOTION_FIELDS * N; k++)
        SM[k] = 0;
    UNMAP();
#if !defined(SPRITE_MOTION_ON)
    sprite_motion_on = 0;
#endif
    IRQ_RESTORE();
    sprite_motion_screen(320, 240, 0, 0, SPRITE_MOTION_WRAP);
}

SM_API void sprite_motion_screen(uint16_t w, uint16_t h, int16_t ox, int16_t oy, uint8_t mode)
{
    IRQ_SAVE();
    MAP();
    p16(0, (int16_t)w);
    p16(2, (int16_t)h);
    p16(4, ox);
    p16(6, oy);
    GP[8] = mode;
    UNMAP();
    IRQ_RESTORE();
}

SM_API void sprite_motion_place(uint8_t i, int32_t x, int32_t y)
{
    IRQ_SAVE();
    MAP();
    put(i, SPRITE_MOTION_F_X, 4, x);
    put(i, SPRITE_MOTION_F_Y, 4, y);
    bool shown = F(SPRITE_MOTION_F_FLAGS, i) & SM_SHOWN;
    int16_t px = pix_x(x), py = pix_y(y);
    UNMAP();
    if (shown) /* (VERA: the task is held off, so port 0 is ours) */
        sprite_move((uint8_t)(SPRITE_MOTION_FIRST + i), (int16_t)(px - SPRITE_MOTION_OFFSET),
                    (int16_t)(py - SPRITE_MOTION_OFFSET));
    IRQ_RESTORE();
}

SM_API void sprite_motion_where(uint8_t i, int32_t *x, int32_t *y)
{
    IRQ_SAVE();
    MAP();
    get(i, SPRITE_MOTION_F_X, 4, x);
    get(i, SPRITE_MOTION_F_Y, 4, y);
    UNMAP();
    IRQ_RESTORE();
}

#define V_MAX 0x7FFFFFL
static int32_t clamp(int32_t v) { return v > V_MAX ? V_MAX : v < -V_MAX ? -V_MAX : v; }

SM_API void sprite_motion_velocity(uint8_t i, int32_t vx, int32_t vy)
{
    vx = clamp(vx);
    vy = clamp(vy);
    IRQ_SAVE();
    MAP();
    put(i, SPRITE_MOTION_F_VX, 3, vx);
    put(i, SPRITE_MOTION_F_VY, 3, vy);
    uint8_t f = (uint8_t)(F(SPRITE_MOTION_F_FLAGS, i) & ~(SM_MOVING | SM_STOPPED | SM_BOUNCED));
    F(SPRITE_MOTION_F_FLAGS, i) = (uint8_t)(f | (vx || vy ? SM_MOVING : 0));
    UNMAP();
#if !defined(SPRITE_MOTION_ON)
    if (vx || vy)
        sprite_motion_on = 1;
#endif
    IRQ_RESTORE();
}

SM_API void sprite_motion_get_velocity(uint8_t i, int32_t *vx, int32_t *vy)
{
    IRQ_SAVE();
    MAP();
    get(i, SPRITE_MOTION_F_VX, 3, vx);
    get(i, SPRITE_MOTION_F_VY, 3, vy);
    UNMAP();
    IRQ_RESTORE();
}

SM_API void sprite_motion_notes(uint8_t i, int16_t *ux, int16_t *uy)
{
#if defined(SPRITE_MOTION_WRAP_NOTES)
    int32_t x, y;
    IRQ_SAVE();
    MAP();
    get(i, SPRITE_MOTION_F_UX, 2, &x);
    get(i, SPRITE_MOTION_F_UY, 2, &y);
    put(i, SPRITE_MOTION_F_UX, 2, 0);
    put(i, SPRITE_MOTION_F_UY, 2, 0);
    UNMAP();
    IRQ_RESTORE();
    *ux = (int16_t)x;
    *uy = (int16_t)y;
#else
    (void)i;
    *ux = *uy = 0;
#endif
}

SM_API void sprite_motion_size(uint8_t i, uint8_t w, uint8_t h)
{
#if defined(SPRITE_MOTION_SIZED)
    IRQ_SAVE();
    MAP();
    F(SPRITE_MOTION_F_WD, i) = (uint8_t)(w - 1);
    F(SPRITE_MOTION_F_HT, i) = (uint8_t)(h - 1);
    UNMAP();
    IRQ_RESTORE();
#else
    (void)i;
    (void)w;
    (void)h;
#endif
}

SM_API uint8_t sprite_motion_flags(uint8_t i, uint8_t clr, uint8_t set)
{
    IRQ_SAVE();
    MAP();
    uint8_t f = (uint8_t)((F(SPRITE_MOTION_F_FLAGS, i) & ~clr) | set);
    F(SPRITE_MOTION_F_FLAGS, i) = f;
    UNMAP();
    IRQ_RESTORE();
    return f;
}

#if !defined(__mos__)
/* ---- the task, on a PC: sprite_motion.S step for step ---- */

#if !defined(SPRITE_MOTION_PUT_C)
#define SPRITE_MOTION_PUT_C(n, px, py)                                                             \
    sprite_move((n), (int16_t)((px) - SPRITE_MOTION_OFFSET), (int16_t)((py) - SPRITE_MOTION_OFFSET))
#endif

static void stop(uint8_t i)
{
    F(SPRITE_MOTION_F_FLAGS, i) = (uint8_t)((F(SPRITE_MOTION_F_FLAGS, i) & ~SM_MOVING) | SM_STOPPED);
}

#if defined(SPRITE_MOTION_WRAP_NOTES)
static void note(uint8_t f, uint8_t i, int16_t by)
{
    int32_t u;
    get(i, f, 2, &u);
    put(i, f, 2, (int16_t)(u + by));
}
#define NOTE(f, i, by) note((f), (i), (by))
#else
#define NOTE(f, i, by) ((void)0)
#endif

static void move_one(uint8_t i)
{
    int16_t w = g16(0), h = g16(2);
    int32_t x0, y0, vx, vy;
    get(i, SPRITE_MOTION_F_X, 4, &x0);
    get(i, SPRITE_MOTION_F_Y, 4, &y0);
    get(i, SPRITE_MOTION_F_VX, 3, &vx);
    get(i, SPRITE_MOTION_F_VY, 3, &vy);
    int32_t x = (int32_t)((uint32_t)x0 + (uint32_t)vx), y = (int32_t)((uint32_t)y0 + (uint32_t)vy);
    int16_t p = pix_x(x), q = pix_y(y);
#if defined(SPRITE_MOTION_Y_UP)
    const int32_t ydir = -1; /* +y moves the pixel up */
#else
    const int32_t ydir = 1;
#endif
#if defined(SPRITE_MOTION_SIZED)
    /* the far edges (right column, bottom row), and the wraps periods */
    int16_t wd = F(SPRITE_MOTION_F_WD, i), ht = F(SPRITE_MOTION_F_HT, i);
    int16_t pw = (int16_t)(w + wd + 1), ph = (int16_t)(h + ht + 1);
#else
    const int16_t wd = 0, ht = 0;
    int16_t pw = w, ph = h;
#endif
    int16_t tp = (int16_t)(p + wd), tq = (int16_t)(q + ht);
    uint8_t mode = GP[8];
    if (mode == SPRITE_MOTION_WRAP) {
        if (tp < 0) {
            x += (int32_t)pw << 16;
            p = (int16_t)(p + pw);
            NOTE(SPRITE_MOTION_F_UX, i, (int16_t)-pw);
        } else if (p >= w) {
            x -= (int32_t)pw << 16;
            p = (int16_t)(p - pw);
            NOTE(SPRITE_MOTION_F_UX, i, pw);
        }
        if (tq < 0) { /* above the top */
            y += ydir * ((int32_t)ph << 16);
            q = (int16_t)(q + ph);
            NOTE(SPRITE_MOTION_F_UY, i, (int16_t)-ph);
        } else if (q >= h) {
            y -= ydir * ((int32_t)ph << 16);
            q = (int16_t)(q - ph);
            NOTE(SPRITE_MOTION_F_UY, i, ph);
        }
    } else if (mode == SPRITE_MOTION_STOP) {
        if (p < 0 || tp >= w || q < 0 || tq >= h) {
            stop(i);
            return;
        }
#if SPRITE_MOTION_BOUNCE
    } else if (mode == SPRITE_MOTION_BOUNCE_MODE) {
        bool bx = (p < 0 && vx < 0) || (tp >= w && vx >= 0);
#if defined(SPRITE_MOTION_Y_UP) /* off the top heading up, the bottom down */
        bool by = (q < 0 && vy >= 0) || (tq >= h && vy < 0);
#else
        bool by = (q < 0 && vy < 0) || (tq >= h && vy >= 0);
#endif
        if (bx) {
            put(i, SPRITE_MOTION_F_VX, 3, -vx);
            x = x0;
        }
        if (by) {
            put(i, SPRITE_MOTION_F_VY, 3, -vy);
            y = y0;
        }
        if (bx || by)
            F(SPRITE_MOTION_F_FLAGS, i) |= SM_BOUNCED;
        p = pix_x(x);
        q = pix_y(y);
#endif
    } else { /* LIMIT */
        if ((x >> 16) < -8192 || (x >> 16) > 8191 || (y >> 16) < -8192 || (y >> 16) > 8191) {
            stop(i);
            return;
        }
    }
    put(i, SPRITE_MOTION_F_X, 4, x);
    put(i, SPRITE_MOTION_F_Y, 4, y);
    if (F(SPRITE_MOTION_F_FLAGS, i) & SM_SHOWN) {
        SPRITE_MOTION_PUT_C((uint8_t)(SPRITE_MOTION_FIRST + i), p, q);
#if defined(SPRITE_MOTION_PLACED_C)
        SPRITE_MOTION_PLACED_C(i, p, q);
#endif
    }
#if defined(SPRITE_MOTION_MOVED_C)
    SPRITE_MOTION_MOVED_C(i, p, q);
#endif
}

void sprite_motion_frame(void)
{
    MAP();
    for (int8_t i = N - 1; i >= 0; --i)
        if (F(SPRITE_MOTION_F_FLAGS, i) & SM_MOVING)
            move_one((uint8_t)i);
    UNMAP();
}

void sprite_motion_task(void)
{
#if defined(SPRITE_MOTION_ON)
    if (*(volatile uint8_t *)(SPRITE_MOTION_ON))
#else
    if (sprite_motion_on)
#endif
        sprite_motion_frame();
}
#endif
