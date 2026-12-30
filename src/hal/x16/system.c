/* system.c — X16 lifecycle, console, timing, banked RAM, platform info. */
#include "prims/song.h"
#include <cbm.h>
#include <cx16.h>
#include <string.h>

#include "sound.h"
#include "hal/hal.h"
#include "vera.h"
#include "core/bank.h"
#include "../../../x16-kit/banks/bankload.h"
#include "services/motion.h"
#if defined(LOGO_FORTH)
void forth_stop_off(void);   /* forth/src/resident.s: Forth's STOP key handler out */
#endif

void spr_init_x16(void);    /* gfx.c */
void spr_shutdown_x16(void);
void snd_shutdown_x16(void);

static uint8_t saved_bank;
/* set at the end of start-up (core/setup.c): before that (too little
   RAM, no LOGO.BNK) the banks may hold no code, and hal_shutdown must
   not call into them (from PR #1 by baxtr) */
bool logo_started;
/* x16-kit/console (console.h, through hal.h): con_init, con_test_open */
#if defined(LOGO_TEST_FILE)
#endif

void hal_init(void)
{
    saved_bank = RAM_BANK;
    ms_on = 0;   /* golden RAM isn't cleared: the mouse is off until used */
    vs_on = 0;   /* ... and the dispatcher isn't installed yet (vsync.s) */
    mt_on = 0;   /* ... and no turtle moves yet (motion.s) */
    mt_any = 0;
    mt_inwait = 0;
    ev_on = ev_logo = ev_any = 0;   /* ... and no WHEN handlers (when.c) */
    ms_clicks = 0;
    sg_on = mb_n = sg_beats = sg_fade = 0;   /* ... and no song, nor its notes (song.c) */
    fm_chosen = 0;   /* ... and PLAY's instrument not chosen (hal.h) */
#if defined(LOGO_TEST_FILE) && !defined(LOGO_MOTION_LIVE)
    mt_waitonly = 1;   /* tests: turtles move only during WAIT (a
                          LOGO_MOTION_LIVE test build moves them always,
                          to watch real-time motion: tmp/ demos) */
#else
    mt_waitonly = 0;
#endif

    /* KERNAL screen mode $80: 320x240 @ 256-colour bitmap on layer 0
       (VRAM $00000) with a 40x30 text layer on top (layer 1). */
    cx16_k_screen_mode_set(0x80);

    cbm_k_chrout(0x0F);   /* ISO character set: real [ ] \ | ~ */

    con_init();           /* our own console on layer 1 (x16-kit/console) */
    gfx_clear(0);
    spr_init_x16();
#if defined(LOGO_TEST_FILE)
    con_test_open();
#endif
}

void hal_shutdown(void)
{
    if (logo_started)   /* else no code in the banks: it calls bank 11 */
        snd_shutdown_x16();
    spr_shutdown_x16();
#if defined(LOGO_FORTH)
    /* Forth's key handler out (forth/src/resident.s): after the 60 Hz
       dispatcher, which (in test builds) hooked the interrupt after it */
    forth_stop_off();
#endif
    RAM_BANK = saved_bank;
    cx16_k_screen_mode_set(0x00);   /* back to 80x60 text */
    cbm_k_chrout(0x8F);             /* back to PETSCII for BASIC */
    cbm_k_chrout(0x93);
}

/* ---- timing ---------------------------------------------------------- */
/* One frame of waiting (WAIT, and the console waiting for a key): the
   next VSYNC, then the trails moving turtles left meanwhile, so they
   keep being drawn while nothing else runs (services/motion.h; between
   instructions eval.c draws them). */
void x16_frame(void)
{
    waitvsync();
#if !defined(LOGO_SELFTEST)   /* (the hardware self-test has no evaluator) */
    if (mt_any)
        motion_drain();
#endif
}

/* the KERNAL's jiffy clock (60ths; back to 0 after 24 hours) */
uint32_t hal_ticks(void) { return cx16_k_rdtim() & 0xFFFFFFUL; }

void hal_wait_ticks(uint16_t ticks)
{
    uint8_t was = mt_inwait;   /* WAIT sets it for its whole length (eval.c) */
    mt_inwait = 1;   /* the test build moves turtles only now (motion.h) */
    while (ticks--)
        x16_frame();
    mt_inwait = was;
}

/* turtle motion's start (services/motion.c): the dispatcher in, which
   runs the motion task (x16/motion.s) */
FARV_STUB(motion_irq_start, (void), (), BANK_VSYNC, vs_install)

/* ---- banked RAM ------------------------------------------------------ */
uint16_t mem_bank_count(void) { return get_numbanks(); }
void     mem_bank_set(uint8_t bank) { RAM_BANK = bank; }
uint8_t  mem_bank_get(void) { return RAM_BANK; }

/* 'D' in LOGO.PRG as built; tools/make_cart.py makes it 'C' in the
   cartridge's copy, whose boot code (cart/boot.s) has already put
   LOGO.BNK in the banks. (Initialised, so it's in the PRG's image, and
   volatile, so the compiler doesn't take it as always 'D'.) */
__attribute__((used)) volatile char hal_code_source = 'D';

/* LOGO.BNK into code banks first .. first + n - 1, each checked by its
   signature, "LG", its number and $5A (x16-kit/banks: bank_load,
   pack_banks.py --id LG). In the cartridge they are in place already
   and are only checked. */
bool hal_load_code(uint8_t first, uint8_t n)
{
    if (hal_code_source != 'C')
        bank_read("LOGO.BNK", 8, first, n);
    return bank_check(first, n, "LG");
}

/* n bytes from low RAM into code bank `bank` at $A000 + at: LOADMODULE
   (core/module.c, bank 15) reloading a module's code. Resident, as it
   maps the bank into the window banked code runs from. */
__attribute__((noinline)) void bank_put(uint8_t bank, uint16_t at, const void *from, uint16_t n)
{
    uint8_t saved = RAM_BANK;
    RAM_BANK = bank;
    memcpy((void *)(0xA000 + at), from, n);
    RAM_BANK = saved;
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
