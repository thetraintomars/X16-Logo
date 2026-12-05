/*
 * hal.h — Hardware Abstraction Layer for X16 Logo.
 *
 * Everything the portable interpreter core needs from the machine goes
 * through this interface. Two implementations exist:
 *   src/hal/x16/   real Commander X16 (VERA, PSG, KERNAL, banked RAM)
 *   src/hal/host/  native macOS/Linux build for fast testing
 *
 * Exactly one of HAL_X16 / HAL_HOST is defined by the Makefile.
 */
#ifndef HAL_H
#define HAL_H

#include <stdbool.h>
#include <stdint.h>

/* ---- lifecycle ------------------------------------------------------- */
void hal_init(void);
void hal_shutdown(void);

/* ---- console (ASCII; '\n' is newline) -------------------------------- */
void con_putc(char c);
void con_puts(const char *s);
void con_putu(uint16_t v);        /* unsigned decimal */
void con_puthex8(uint8_t v);
int  con_getc(void);              /* blocking; returns -1 on end of input */
int  con_poll(void);              /* non-blocking; returns -1 if no key   */
/* Read one line of input (without the newline) into buf, NUL-terminated.
   Returns its length, or -1 at end of input. */
int  con_readline(char *buf, uint16_t max);
bool con_interactive(void);       /* show prompts? */

/* ---- timing ---------------------------------------------------------- */
#define HAL_TICKS_PER_SEC 60
void hal_wait_ticks(uint16_t ticks);  /* 1 tick = 1/60 s (one VSYNC) */

/* ---- banked RAM -------------------------------------------------------
 * The X16 exposes banked RAM through an 8 KB window at $A000-$BFFF.
 * Bank 0 is reserved for the KERNAL. Use MEM_WINDOW[0..BANK_SIZE-1]
 * after selecting a bank with mem_bank_set().
 */
#define BANK_SIZE 0x2000u
uint16_t mem_bank_count(void);    /* total banks, incl. bank 0 (64..256) */
/* Load the banked code image (LOGO.BNK) into banks first..first+n-1 and
   check each bank's signature. Always true on the host. */
bool     hal_load_code(uint8_t first, uint8_t n);
void     mem_bank_set(uint8_t bank);
uint8_t  mem_bank_get(void);

/* ZEROPAGE: place a variable in zero page on the X16 (hand-written
   assembly addresses it with 2-byte zero-page instructions) */
#if defined(HAL_X16)
#define ZEROPAGE __attribute__((section(".zp.bss")))
#else
#define ZEROPAGE
#endif

#if defined(HAL_X16)
#define MEM_WINDOW ((volatile uint8_t *)0xA000)
#else
extern uint8_t *hal_host_window;
#define MEM_WINDOW (hal_host_window)
#endif

/* ---- graphics (320x240, 256 colours, origin top-left) ---------------- */
#define GFX_WIDTH  320
#define GFX_HEIGHT 240
void gfx_clear(uint8_t color);
void gfx_plot(int16_t x, int16_t y, uint8_t color);   /* clipped */
void gfx_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t color);

/* ---- turtle sprite --------------------------------------------------- */
void spr_show(bool visible);
void spr_move(int16_t x, int16_t y);   /* centre of sprite, screen coords */

/* ---- sound (VERA PSG) ------------------------------------------------ */
#define SND_VOICES 16
void snd_tone(uint8_t voice, uint16_t hz, uint8_t volume /*0-63*/);
void snd_off(uint8_t voice);

/* ---- platform info --------------------------------------------------- */
const char *hal_platform_name(void);
/* VERA firmware version, or 0.0.0 on host; returns true if FX available */
bool hal_vera_version(uint8_t *major, uint8_t *minor, uint8_t *patch);

#endif /* HAL_H */
