/* system.c — X16 lifecycle, console, timing, banked RAM, platform info. */
#include <cbm.h>
#include <cx16.h>

#include "hal/hal.h"
#include "vera.h"

void spr_init_x16(void);    /* gfx.c */
void spr_shutdown_x16(void);
void snd_shutdown_x16(void);

static uint8_t saved_bank;
#if defined(LOGO_TEST_FILE)
static void test_open(void);
#endif

void hal_init(void)
{
    saved_bank = RAM_BANK;

    /* KERNAL screen mode $80: 320x240 @ 256-colour bitmap on layer 0
       (VRAM $00000) with a 40x30 text layer on top (layer 1). */
    cx16_k_screen_mode_set(0x80);

    cbm_k_chrout(0x0F);   /* switch console to ISO mode: real [ ] \ | ~ */
    cbm_k_chrout(0x05);   /* white text                                  */
    cbm_k_chrout(0x01);   /* swap fg/bg …                                */
    cbm_k_chrout(0x90);   /* … set (now fg) to black = colour 0 = transparent */
    cbm_k_chrout(0x01);   /* swap back: white on transparent             */
    cbm_k_chrout(0x93);   /* clear text layer                            */

    gfx_clear(0);
    spr_init_x16();
#if defined(LOGO_TEST_FILE)
    test_open();
#endif
}

void hal_shutdown(void)
{
    snd_shutdown_x16();
    spr_shutdown_x16();
    RAM_BANK = saved_bank;
    cx16_k_screen_mode_set(0x00);   /* back to 80x60 text */
    cbm_k_chrout(0x8F);             /* back to PETSCII for BASIC */
    cbm_k_chrout(0x93);
}

/* ---- console --------------------------------------------------------- */
void con_putc(char c)
{
    cbm_k_chrout(c == '\n' ? 0x0D : (uint8_t)c);
}

int con_poll(void)
{
    uint8_t c = cbm_k_getin();
    if (!c)
        return -1;
    return c == 0x0D ? '\n' : c;
}

int con_getc(void)
{
    int c;
    while ((c = con_poll()) < 0)
        waitvsync();
    return c;
}

#if defined(LOGO_TEST_FILE)
/* Test build: input comes from the file TEST.LG instead of the keyboard,
   so the golden tests can run unattended in the emulator. */
#define TEST_LFN 2
static bool test_eof;

static void test_open(void)
{
    cbm_k_setnam("TEST.LG");
    cbm_k_setlfs(TEST_LFN, 8, 2);
    if (cbm_k_open())
        test_eof = true;
}

int con_readline(char *buf, uint16_t max)
{
    if (test_eof)
        return -1;
    uint16_t n = 0;
    bool got_line = false;
    cbm_k_chkin(TEST_LFN);
    for (;;) {
        uint8_t c = cbm_k_chrin();
        uint8_t st = cbm_k_readst();
        if (st & ~0x40) {             /* error: no byte */
            test_eof = true;
            break;
        }
        if (c == '\n' || c == '\r') {
            got_line = true;
        } else if (n + 1 < max) {
            buf[n++] = (char)c;
        }
        if (st & 0x40) {              /* that was the last byte */
            test_eof = true;
            break;
        }
        if (got_line)
            break;
    }
    cbm_k_clrch();
    buf[n] = 0;
    if (test_eof && n == 0 && !got_line)
        return -1;
    return n;
}

bool con_interactive(void) { return false; }
#else
int con_readline(char *buf, uint16_t max)
{
    /* KERNAL screen editor: the user edits the line, RETURN ends it */
    uint16_t n = 0;
    for (;;) {
        uint8_t c = cbm_k_basin();
        if (c == 0x0D)
            break;
        if (n + 1 < max)
            buf[n++] = (char)c;
    }
    buf[n] = 0;
    cbm_k_chrout(0x0D);
    return n;
}

bool con_interactive(void) { return true; }
#endif

/* ---- timing ---------------------------------------------------------- */
void hal_wait_ticks(uint16_t ticks)
{
    while (ticks--)
        waitvsync();
}

/* ---- banked RAM ------------------------------------------------------ */
uint16_t mem_bank_count(void) { return get_numbanks(); }
void     mem_bank_set(uint8_t bank) { RAM_BANK = bank; }
uint8_t  mem_bank_get(void) { return RAM_BANK; }

#define BANK_SIG ((volatile uint8_t *)0xBFFC)   /* "LG", bank#, 0x5A */

bool hal_load_code(uint8_t first, uint8_t n)
{
    uint8_t saved = RAM_BANK;
    for (uint8_t i = 0; i < n; ++i) {   /* forget any earlier image */
        RAM_BANK = (uint8_t)(first + i);
        BANK_SIG[0] = 0;
    }
    /* headerless load (secondary address 2) to $A000; the KERNAL moves
       on to the next bank each time it passes $BFFF */
    cbm_k_setnam("LOGO.BNK");
    cbm_k_setlfs(1, 8, 2);
    RAM_BANK = first;
    cbm_k_load(0, (void *)0xA000);

    bool ok = true;
    for (uint8_t i = 0; i < n; ++i) {
        RAM_BANK = (uint8_t)(first + i);
        if (BANK_SIG[0] != 'L' || BANK_SIG[1] != 'G' || BANK_SIG[2] != first + i ||
            BANK_SIG[3] != 0x5A)
            ok = false;
    }
    RAM_BANK = saved;
    return ok;
}

/* ---- platform info --------------------------------------------------- */
const char *hal_platform_name(void)
{
    return EMULATOR.detect[0] == '1' && EMULATOR.detect[1] == '6'
               ? "X16 EMULATOR"
               : "COMMANDER X16";
}

bool hal_vera_version(uint8_t *major, uint8_t *minor, uint8_t *patch)
{
    VERA.control = 63 << 1;  /* DCSEL = 63 exposes the version bytes */
    bool ok = VERA.display.dcver0 == 'V';
    *major = VERA.display.dcver1;
    *minor = VERA.display.dcver2;
    *patch = VERA.display.dcver3;
    VERA.control = 0;
    if (!ok) {
        *major = *minor = *patch = 0;
        return false;
    }
    /* FX (line helper, polygon fill, cache writes) arrived in 0.3.1 */
    return *major > 0 || *minor > 3 || (*minor == 3 && *patch >= 1);
}
