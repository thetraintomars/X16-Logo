/*
 * hal.h — Hardware Abstraction Layer for X16 Logo.
 *
 * Everything the portable interpreter core needs from the machine goes
 * through this interface. Two implementations exist:
 *   src/hal/x16/   real Commander X16 (VERA, PSG, YM2151, KERNAL, banked RAM)
 *   src/hal/host/  native macOS/Linux build for fast testing; also the
 *                  simplest example of a port
 *
 * Exactly one of HAL_X16 / HAL_HOST is defined by the Makefile. A new
 * port implements every function declared here (docs/PORTING.md lists
 * what else it must provide, chiefly the banked-RAM window).
 */
#ifndef HAL_H
#define HAL_H

#include <stdbool.h>
#include <stdint.h>

/* Interrupts off and on, around C's writes to state that an interrupt
   task reads (the rules for tasks: x16/vsync.s). Nothing on the host,
   where the tasks run between instructions. Never across a call that
   can fail with a Logo error: CLI would be skipped. */
#if defined(HAL_X16)
#define SEI() __asm__ volatile("sei")
#define CLI() __asm__ volatile("cli")
#else
#define SEI() ((void)0)
#define CLI() ((void)0)
#endif

/* ---- lifecycle ------------------------------------------------------- */
void hal_init(void);
void hal_shutdown(void);

/* ---- console (ASCII; '\n' is newline) -------------------------------- */
void con_putc(char c);
void con_puts(const char *s);
void con_putu(uint16_t v);        /* unsigned decimal */
void con_puthex8(uint8_t v);
/* The next character of the input stream - the keyboard, or the test
   file in test builds, standard input on the host - not echoed; waits
   for one. Return is '\n'. -1 at end of input. */
int  con_getc(void);
int  con_poll(void);              /* non-blocking; returns -1 if no key   */
/* con_getc, but giving up after `ticks` 60ths of a second: CON_TIMEOUT
   if no key came. Builds that read their input from a file (the host,
   the X16 test build) just read the next character. */
#define CON_TIMEOUT (-2)
/* con_readline: a WHEN handler fired while the line was being typed
   (when_poll); the text so far is in buf, its length in con_resume.
   The caller runs the handlers, prompts again and calls con_readline
   again, which starts from that text (con_resume, then 0). */
#define CON_EVENT (-3)
/* con_readline: the STOP key (Ctrl+C) abandoned the line */
#define CON_STOP (-4)
extern uint16_t con_resume;
/* after a CON_EVENT's handlers: true if they wrote nothing on the screen,
   so the line being typed is still where it was and the prompt needs no
   printing again (the console starts the handlers' new line only when
   they print: a handler for every beat mustn't scroll the screen) */
bool con_event_quiet(void);
/* set by the REPL while it reads a line at the top level (nothing
   running): only then may con_readline return CON_EVENT */
extern uint8_t con_wake;
int  con_getc_wait(uint16_t ticks);
bool con_keyp(void);              /* would con_getc have a character now? */
/* Has the user asked to stop the running program (STOP key: Ctrl+C or
   Pause/Break on the X16; Ctrl+C on the host)? Clears the request and
   any keys typed. */
bool hal_stop_key(void);
/* Read one line of input (without the newline) into buf, NUL-terminated.
   Returns its length, or -1 at end of input. Up and Down bring back the
   lines typed before (con_recall), also in the test builds, which read
   these key codes from their input. */
int  con_readline(char *buf, uint16_t max);
#define CON_KEY_UP   0x91
#define CON_KEY_DOWN 0x11
/* Command-line history: the line `back` lines ago (0: the last) into
   buf, NUL-ended (max must be at least 256; lines are kept up to 255
   characters); its length, or -1 if there aren't that many. Provided by
   the core (core/history.c). */
int  con_history(uint8_t back, char *buf, uint16_t max);
/* The line editors' Up and Down keys (hal/con.c): move *back (-1: the
   line being typed) through the history and put that line in buf; Down
   past the newest leaves an empty line. Returns buf's new length (len if
   nothing changed). */
uint16_t con_recall(int8_t *back, uint8_t key, char *buf, uint16_t max, uint16_t len);
bool con_interactive(void);       /* show prompts? */

/* Screen layout (UCBLogo TEXTSCREEN / SPLITSCREEN / FULLSCREEN): text
   only, graphics with a few text lines at the bottom, or graphics only.
   The host build only records the mode. */
enum { SCREEN_TEXT, SCREEN_SPLIT, SCREEN_FULL };
void    screen_set(uint8_t mode);
uint8_t screen_get(void);
/* SETSPLIT: SPLITSCREEN's rows of text, n in 320x240 (twice as many in
   640x480); the layout shown is laid out again */
void    screen_split_rows(uint8_t n);
/* The text window: the whole screen in SCREEN_TEXT, the strip under
   the graphics otherwise (40x30 / 40x5; 80x60 / 80x10 in GFX_HIRES).
   CLEARTEXT, CURSOR, SETCURSOR (prims/screen.c). Positions are column,
   row from its top left. con_set_cursor does nothing and gives false
   if (x, y) is outside the window. The host keeps the same cursor as
   the X16 would (from what con_putc prints), so tests agree. */
void con_clear_text(void);
/* the text layer's cell (x, y): character ch in colours attr
   (background << 4 | foreground, 0 transparent), and character code
   c's 8x8 shape (rows top first, bit 7 the left pixel): tiles
   (services/tiles.c). The host keeps neither. */
void con_cell(uint8_t x, uint8_t y, uint8_t ch, uint8_t attr);
void con_glyph(uint8_t c, const uint8_t rows[8]);
void con_cursor(uint8_t *x, uint8_t *y);
bool con_set_cursor(uint16_t x, uint16_t y);

/* ---- files ------------------------------------------------------------
 * Text files, up to HAL_FILES open at once, each reading or writing.
 * Names are relative to the program's directory, e.g. "LOGOLIB/MAP.LG"
 * (X16: next to LOGO.PRG, at most HAL_NAME_MAX characters; host: under
 * $LOGO_FSROOT, default "lib"). Mode 'r' reads, 'w' writes (replacing
 * the file), 'a' adds to its end, 'u' reads and writes (OPENUPDATE: the
 * file is made if it isn't there, and the position starts at its end).
 * A file has one position, counted in bytes from 0, for reading and
 * writing alike. Bytes are read as they are (hal_fgetc: any of 0-255);
 * hal_freadline ends a line at '\n' or '\r'. X16 cartridge build: a file to read
 * that isn't on the drive may come from the cartridge (x16/file.c). */
#define HAL_FILES    6   /* Tim, 2026-12-11; X16: logical files 4-9 */
#define HAL_NAME_MAX 40
int8_t hal_fopen(const char *name, char mode);   /* handle, or -1        */
int    hal_freadline(int8_t h, char *buf, uint16_t max); /* like con_readline;
                                     a longer line is cut, HAL_LONG added */
#define HAL_LONG 0x4000   /* hal_freadline, ED_OP_READLINE: it didn't fit */
int    hal_fgetc(int8_t h);           /* next character, -1 at the end    */
bool   hal_feof(int8_t h);            /* nothing more to read             */
bool   hal_fputc(int8_t h, char c);   /* '\n' ends a line; false: error   */
uint8_t hal_fclose(int8_t h);         /* how writing went (below); ignores
                                         -1 and closed handles (0)        */
void   hal_fdelete(const char *name); /* ERASEFILE; nothing if not there  */
bool   hal_ftell(int8_t h, uint32_t *pos); /* false: not known (cartridge) */
bool   hal_fseek(int8_t h, uint32_t pos);  /* false: can't (cartridge)     */

/* Room on the card. A full card is damaged by CMDR-DOS (ROM r49, in
   x16emu: files written then lose their clusters, and so may a file
   already there; docs/NEXT.md 2026-12-26), so writing stops
   HAL_MARGIN_KB short of full. hal_room is how many more 256-byte
   pages may be written (at most HAL_ROOM_MAX; HAL_ROOM_ANY: no limit,
   as for x16emu's host folder; the margin makes pages close enough):
   hal_room_for reads it from the drive, false if n more bytes won't
   fit. hal_fputc counts it down, a page at a time, and once it is 0
   reads it again (the most may have been reached, or another file
   written), then drops the bytes and marks the file. hal_fopen won't
   open a file to write with no room at all (before "@:" empties it):
   it gives -1 with hal_full set, and err_cant_open then says "Not
   enough room on the card for x". hal_fclose then
   gives HAL_CUT (bytes were dropped) and/or HAL_WERR (a write or the
   drive failed), 0 if all went well. Host: LOGO_FREE_KB sets the free
   space, less what has been written since (no limit without it). */
#define HAL_MARGIN_KB 64
#define HAL_ROOM_ANY  0xFFFFu
#define HAL_ROOM_MAX  0xFFFEu   /* 16 MB */
#define HAL_CUT  1
#define HAL_WERR 2
extern uint16_t hal_room;
extern uint32_t hal_room_kb;   /* the same in KB, not capped (ROOM);
                                  HAL_ROOM_ANY_KB: no limit */
#define HAL_ROOM_ANY_KB 0xFFFFFFFFul
extern bool hal_full;   /* the last hal_fopen: refused, no room */
bool hal_room_for(uint32_t n);

/* Directory listings (DIR, FILES, DIRS), one at a time: hal_dir_open
   lists folder `path` ("" for the program's folder) with names matching
   `pattern` (* and ? wildcards, case ignored; "" for all), only folders
   if dirs_only, false if the folder can't be read; hal_dir_next gives
   one entry (name NUL-ended, at most max-1 characters; *is_dir true for
   a folder), false at the end; hal_dir_close ends it. In any order. */
bool hal_dir_open(const char *path, const char *pattern, bool dirs_only);
bool hal_dir_next(char *name, uint8_t max, bool *is_dir);
void hal_dir_close(void);

/* MORE: page the screen's output until the next prompt. After
   CON_MORE_ROWS rows (a newline, or CON_MORE_COLS characters, ends a
   row) the console prints "-- more --" and waits for a key (con_getc):
   Space, a page more; Return, a line more; STOP, Esc, Q or the end of
   the input: drop the rest and stop the program (con_more_stopped makes
   hal_stop_key say so once). Output to a file or the editor isn't
   paged. Shared by both platforms (hal/con.c): their con_putc asks
   con_more_pass first, their hal_stop_key con_more_stopped. */
extern uint8_t con_more_cols;   /* 40; 80 in GFX_HIRES */
extern uint8_t con_more_rows;   /* the text screen's rows less the prompt: 29, 59 */
#define CON_MORE_COLS con_more_cols
#define CON_MORE_ROWS con_more_rows
void con_more_start(void);
void con_more_end(void);    /* the REPL: at each prompt, after an error */
bool con_more_pass(char c); /* false: drop c */
bool con_more_stopped(void);

/* Console output to a file: while con_output is a handle, con_putc (and
   so PRINT, PO, ...) writes there instead of the screen; -1 is the
   screen. SAVE and SETWRITE use it. CON_TO_EDITOR sends it into the
   editor's text instead (EDIT, services/edbuf.c ed_putc). (hal/con.c) */
extern int8_t con_output;
#define CON_TO_EDITOR (-2)
/* CON_TO_COUNT: only counted, in con_count (SAVE measures what it will
   write, to know it fits: hal_room_for) */
#define CON_TO_COUNT (-3)
extern uint32_t con_count;
/* con_putc's first step on every platform: true if c went to a file or
   the editor (con_output), false if it belongs on the screen */
bool con_redirected(char c);
/* DRIBBLE: a file handle that also gets everything shown on the screen
   (con_redirected) and every line typed (repl.c), or -1 */
extern int8_t con_dribble;

/* ---- the editor's screen (EDIT, services/editor.c) ---------------------
 * A full screen of ED_COLS x ED_ROWS text cells, separate from the
 * console: ed_screen(true) shows it, ed_screen(false) brings back the
 * console and the graphics as they were. ed_row draws row y: n characters
 * of s, then blanks to the end of the row (reverse colours for the status
 * line); ed_cursor shows or hides the cursor at a cell. Keys come from
 * con_getc. X16: code bank 11 (call from there). Host: an in-memory
 * screen, ed_screen_text gives row y of it (tests). */
#define ED_COLS 80
#define ED_ROWS 60
void ed_screen(bool on);
void ed_row(uint8_t y, const char *s, uint8_t n, bool reverse);
void ed_cursor(uint8_t x, uint8_t y, bool on);

/* ---- timing ---------------------------------------------------------- */
#define HAL_TICKS_PER_SEC 60
void hal_wait_ticks(uint16_t ticks);  /* 1 tick = 1/60 s (one VSYNC) */
/* a 60 Hz tick count (TIMER, WAIT). It goes back to 0 after
   HAL_TICKS_WRAP ticks (the X16's KERNAL clock: 24 hours); differences
   are taken modulo that (prims/sound.c ticks_since). The host counts
   the ticks WAIT waits, so tests are deterministic. */
uint32_t hal_ticks(void);
#define HAL_TICKS_WRAP 5184000UL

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

/* ---- graphics (origin top-left) --------------------------------------
 * Two modes (PLAN §5); callers don't depend on which. Routines clip to
 * the screen.
 *   GFX_LORES  320x240, 256 colours, 1 byte per pixel; GFX_WIDTH x
 *              GFX_HEIGHT. A colour is a palette entry.
 *   GFX_HIRES  640x480, 4 colours, 2 bits per pixel (Step 8d; hal/hires.c,
 *              shared by both platforms). The four are palette entries
 *              240-243 (gfx_hires_colors copies chosen colours there), so
 *              pen colours 240-243 draw them solid and gfx_read gives
 *              240-243. Any other pen colour is drawn as a 4x4 ordered
 *              (Bayer) pattern of the two nearest of the four mixed in the
 *              nearest proportion, or as the nearest one with dithering
 *              off (gfx_dither). The same VRAM bytes as GFX_LORES (76,800).
 * Both keep the same VRAM: gfx_checksum means the same in both.
 *
 * Each routine is one function that looks at the mode itself, not a
 * table of pointers: on the 6502 a direct call is smaller and faster at
 * every call site (and the X16's turtle and FILL code banks are full). */
#define GFX_WIDTH  320
#define GFX_HEIGHT 240
#define GFX_HIRES_WIDTH  640
#define GFX_HIRES_HEIGHT 480
#define GFX_BYTES  76800u   /* the bitmap in either mode */
enum { GFX_LORES, GFX_HIRES };
extern uint8_t gfx_m;            /* GFX_LORES or GFX_HIRES (gfx_set_mode sets it) */
static inline uint16_t gfx_width(void) { return gfx_m ? GFX_HIRES_WIDTH : GFX_WIDTH; }
static inline uint16_t gfx_height(void) { return gfx_m ? GFX_HIRES_HEIGHT : GFX_HEIGHT; }
static inline uint8_t gfx_mode_get(void) { return gfx_m; }
void    gfx_clear(uint8_t color);
void    gfx_plot(int16_t x, int16_t y, uint8_t color);
void    gfx_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t color);
/* nonzero: gfx_plot and gfx_line XOR their colour into the pixels
   instead of setting them (PENREVERSE: the same line again takes it
   away). Lo-res XORs the colour number; hi-res the pixel's 2-bit value
   with the colour's pattern. GFX_XOR_TAIL leaves out a line's first
   pixel (a moving turtle's trail: each piece starts where the last
   ended, and XORing that pixel twice would take it away). Whoever sets
   it clears it after. */
#define GFX_XOR      1
#define GFX_XOR_TAIL 2
extern uint8_t gfx_xor;
/* X16: plot and line may be called from anywhere (resident stubs into
   bank 15); read, span, scan, leaves and solid are in bank 13 (FILL's):
   call them from there */
uint8_t gfx_read(int16_t x, int16_t y);   /* 0 off the screen */
/* a horizontal run of pixels x0..x1 (inclusive) on row y, clipped: FILL
   and LABEL (prims/fill.c) */
void    gfx_span(int16_t x0, int16_t x1, int16_t y, uint8_t color);
/* FILL's row scan: from x towards end (either way, end included), how
   many pixels come before the first one that is colour (want true) or
   isn't (want false); all of them (|end - x| + 1) if none. A count, so
   it means the same whichever way it goes, even when x == end. x, end
   and y must be on the screen. X16: one VRAM address set then the data
   port read with auto-increment or -decrement, far faster than gfx_read
   for each pixel. */
uint16_t gfx_scan(int16_t x, int16_t end, int16_t y, uint8_t color, bool want);
/* FILL: does drawing in `color` leave some pixels reading as `old`
   (gfx_read's colour)? Is `color` drawn as one colour throughout?
   (Lo-res: leaves is color == old, solid always.) */
bool    gfx_leaves(uint8_t color, uint8_t old);
bool    gfx_solid(uint8_t color);
/* Switch to GFX_LORES or GFX_HIRES: the screen is cleared (colour 0); the
   console, MORE's page size and the mouse's range follow (80x60 text in
   GFX_HIRES). Sprites and their places are the caller's (turtles). */
void gfx_set_mode(uint8_t m);
/* GFX_HIRES's four colours: the palette entries whose colours to copy to
   240-243 (now, if GFX_HIRES, and whenever it starts); and dithering on
   or off. Both last until changed. */
void gfx_hires_colors(const uint8_t c[4]);
void gfx_dither(bool on);
/* The mouse (MOUSEPOS BUTTONP BUTTON CLICKPOS: prims/input.c). The first
   call turns it on; until then nothing is shown. x, y: the pointer's
   pixel on the graphics screen (0..width-1, 0..height-1); buttons: held
   now (bit 0 left, 1 right, 2 middle); click: the button of the last
   press (1 left, 2 right, 3 middle; 0 none), taken (set back to 0) if
   take_click; cx, cy: where that press was (where the pointer started,
   before any). Presses are noticed between calls, however far apart.
   X16: the KERNAL's pointer (sprite 0, image at VRAM $13000), sampled
   60 times a second by our interrupt (x16/vsync.s, mouseirq.s); code bank 15.
   Host: a mouse that doesn't move, from LOGO_MOUSE="x y buttons"
   (default the centre, as the X16's pointer starts; buttons also make
   one click there). */
struct hal_mouse {
    int16_t x, y;
    uint8_t buttons, click;
    int16_t cx, cy;
};
void mouse_get(struct hal_mouse *m, bool take_click);

/* Joystick n (JOYSTICK: prims/input.c): 0 is the keyboard (the X16
   KERNAL's mapping), 1-4 SNES-style controllers. False if none is
   connected; else *held has a bit set for each button held:
   bit 0 right, 1 left, 2 down, 3 up, 4 start, 5 select, 6 Y, 7 B,
   8 R, 9 L, 10 X, 11 A (the KERNAL's order, made active-high).
   X16: the KERNAL's JOYSTICK_GET (its interrupt reads the controllers);
   code bank 15. Host: LOGO_JOY="n held" for one connected joystick. */
bool joy_get(uint8_t n, uint16_t *held);

/* Adler-style checksum of every pixel in row order (s1 = sum of pixels,
   s2 = sum of the running s1, both mod 2^16; result s2 << 16 | s1).
   0 for a blank (all colour 0) screen. Used by the tests. */
uint32_t gfx_checksum(void);

/* ---- turtle sprites -------------------------------------------------- */
/* Turtle n (1..SPR_TURTLES) is hardware sprite n; sprite 0 is the
   mouse pointer. The HAL keeps no state per sprite: spr_set gives all
   of it each time. */
#define SPR_TURTLES 32
/* sprite n centred on screen pixel (x, y), showing image k: the turtle
   at heading 10*k (k < SPR_HEADINGS), the triangle at heading 20*(k -
   SPR_IMG_TRIANGLE), or shape k - SPR_IMG_SHAPE + 1. Call
   spr_load_images before showing a turtle or triangle (X16: until then
   SELFTEST.PRG shows a plain arrow, LOGO.PRG nothing useful). */
#define SPR_HEADINGS     36
#define SPR_TRI_HEADINGS 18
#define SPR_IMG_TRIANGLE 36
#define SPR_IMG_SHAPE    64
#define SPR_SHAPES       32   /* PUTSH shapes 1..32, 16x16, 8 bpp */
void spr_set(uint8_t n, int16_t x, int16_t y, uint8_t k, bool visible);
/* sprite n's centre to pixel (x, y), image and visibility as they are
   (the motion task: services/motion.h; on the X16 x16/motion.s writes
   the same registers itself) */
void spr_move(uint8_t n, int16_t x, int16_t y);
/* Copy the turtle's 36 images then the triangle's 18 (4 bpp, 128 bytes
   each; tools/make_sprites.py) from a banked-RAM data bank into VRAM
   and use them from then on. Restores the RAM bank. (Shapes are made
   blank by the caller: turtles_init, with spr_shape_put_row.) */
void spr_load_images(uint8_t bank);
/* row r (0..15) of shape s (1..SPR_SHAPES): 16 colours, 0 transparent */
void spr_shape_put_row(uint8_t s, uint8_t r, const uint8_t *px);
void spr_shape_get_row(uint8_t s, uint8_t r, uint8_t *px);

/* ---- sound (VERA PSG) ------------------------------------------------ */
#define SND_VOICES 16
#define SND_MAX_HZ 24411   /* the largest that gives a 16-bit PSG frequency */
/* PSG frequency word = Hz * 2^17 / 48828.125 = Hz * 2.68435, taken as
   Hz * 2749 / 1024 (0.008% sharp); the host uses it for the checksum */
#define SND_FREQ_WORD(hz) ((uint16_t)(((uint32_t)(hz) * 2749u) >> 10))
/* X16: snd_tone, snd_off and the snd_bg_* / snd_quiet calls below are
   in code bank 11 (BANK_SOUND): call them from there or through FARV */
void snd_tone(uint8_t voice, uint16_t hz, uint8_t volume /*0-63*/);
void snd_off(uint8_t voice);
/* Test builds: a running checksum of every PSG register write (on the
   X16 read back from VRAM), printed as "sound XXXXXXXX" after a run so
   golden tests check sound on both builds; 0 if nothing was played. */
uint32_t snd_checksum(void);

/* The background queue (BGTONE): notes played one after another on
   voice SND_BG_VOICE by the 60 Hz interrupt while the program runs on.
   snd_bg_add queues hz (0: a rest) for ticks (>= 1) 60ths, false if
   the queue is full; snd_bg_busy is true until the last note has ended;
   snd_quiet empties the queue and silences the voice. On the host the
   queue plays only while hal_wait_ticks waits, one tick at a time. */
#define SND_BG_VOICE 14   /* Logo voice 15; TONE has 16 (prims/sound.c) */
#define SND_VOLUME   63    /* PSG volume used by TONE and BGTONE (0-63) */
bool snd_bg_add(uint16_t hz, uint16_t ticks);
bool snd_bg_busy(void);
void snd_quiet(void);
void sound_stop_all(void);   /* snd_quiet from any bank (far.c): the STOP key */

/* ---- sound (YM2151 FM) ----------------------------------------------
 * X16: through the ROM's audio bank (src/hal/x16/fm.s). fm_text is the
 * buffer for PLAY's notes (X16 BASIC FMPLAY notation): FM_TEXT_MAX
 * characters, with room for 256 more bytes past any length up to that
 * (a word's text and its NUL, see obj_text). fm_play plays len of them
 * on FM_CHANNEL and returns when they have played or the STOP key was
 * pressed; fm_patch_load loads ROM instrument 0..FM_PATCHES-1 into it;
 * fm_stop releases its note. A port without FM can make these do
 * nothing. Host: logged (LOGO_TRACE_SND). */
#define FM_CHANNEL   7   /* Logo voice 24 (the voices below take 17-22) */
#define FM_TEXT_MAX  255
#define FM_PATCHES   163
char *fm_text(void);
void fm_play(uint8_t len);
void fm_patch_load(uint8_t patch);
void fm_stop(void);

/* BGPLAY's queue: YM2151 key codes (octave in bits 6-4, note code in
   3-0, as register $28) played one after another on FM_BG_CHANNEL by
   the 60 Hz interrupt while the program runs on, each let go one tick
   before its end so repeated notes are heard. fm_bg_add queues kc
   (FM_REST: a rest) for ticks (>= 1) 60ths, false if the queue is
   full; fm_bg_busy is true until the last note has ended; fm_bg_patch
   loads a ROM instrument into the channel. snd_quiet empties this queue
   too. X16: code bank 11. Host: played while hal_wait_ticks waits,
   logged with LOGO_TRACE_SND. */
#define FM_BG_CHANNEL 6   /* Logo voice 23 */
#define FM_BG_QUEUE   128   /* entries (one is always left free) */
#define FM_REST       0xFF
bool fm_bg_add(uint8_t kc, uint16_t ticks);
bool fm_bg_busy(void);
void fm_bg_patch(uint8_t patch);
/* fm_chosen: 1 once INSTRUMENT has chosen PLAY's and BGPLAY's
   instrument (prims/voices.c), else the first PLAY or BGPLAY loads the
   piano (prims/sound.c). Golden RAM on the X16 ($04F0), cleared by
   hal_init: INSTRUMENT is in BANK_VOICES, PLAY in BANK_SOUND. */
extern volatile uint8_t fm_chosen;

/* ---- voices (the sound engine, stage 1: 2026-12-23) -----------------
 * Voices that play in the background, each with its own wave, volume,
 * speakers and envelope, stepped once a frame (60 Hz) by the platform:
 * on the X16 the PSG's 16 voices, by an interrupt task (x16/voices.c,
 * voiceirq.s; code bank 22); on the host by hal_wait_ticks, logged
 * with LOGO_TRACE_SND. Voices are numbered 0..VOICES-1 here (Logo's
 * 1..16). The portable part (prims/voices.c) works out pitches and the
 * envelope's rates; the platform only steps them. FM and MIDI voices
 * (FM since 2026-12-23: fmv_* below) sit beside them as Logo's 17-24.
 *
 * An envelope moves the voice's level (volume * 256, 0 .. 63 * 256):
 * up to peak at attack per tick, down to sustain at decay per tick,
 * held while the note lasts, then down to 0 at release per tick, when
 * the voice is free again. A rate of VOICE_NOW is a jump.
 *
 * voice_wave: wave (VOICE_PULSE, _SAW, _TRIANGLE, _NOISE) and pulse
 *   width (0-63, 63 an even square), for the next note and the one
 *   playing. voice_pan: VOICE_LEFT, VOICE_RIGHT or both (OR'ed).
 * voice_shape: the voice's envelope for its next notes: rising from 0
 *   to peak, then to sustain; the rates are levels per tick (at the
 *   start: peak and sustain 63, every rate VOICE_NOW).
 * voice_start: a note of PSG frequency word freq (SND_FREQ_WORD) for
 *   ticks 60ths then released (0: held until voice_release).
 * voice_release: let the note go (its release starts). voice_busy:
 *   true until the release has ended. voice_level: the level's top
 *   byte now, 0-63. voices_quiet: every voice silent and free now.
 * TONE and BGTONE have voices of their own: TONE_VOICE, SND_BG_VOICE. */
#define VOICES         16
#define VOICE_PULSE    0x00
#define VOICE_SAW      0x40
#define VOICE_TRIANGLE 0x80
#define VOICE_NOISE    0xC0
#define VOICE_LEFT     0x40
#define VOICE_RIGHT    0x80
#define VOICE_NOW      0x4000   /* a rate that covers 0..63 in one tick */
#define V_REWRITE      0x01     /* (platforms) a volume register to write next frame */
void voice_wave(uint8_t v, uint8_t wave, uint8_t width);
void voice_pan(uint8_t v, uint8_t pan);
void voice_shape(uint8_t v, uint8_t peak, uint8_t sustain, uint16_t attack,
                 uint16_t decay, uint16_t release);
void voice_start(uint8_t v, uint16_t freq, uint16_t ticks);
void voice_release(uint8_t v);
bool voice_busy(uint8_t v);
uint8_t voice_level(uint8_t v);
void voices_quiet(void);   /* the FM voices' notes too */
/* voices_busy: true while any voice (PSG or FM) sounds, its release
   included, or a song plays: SOUNDP (prims/sound.c). X16: bank 22,
   reached from bank 11 through voices_busy_far (x16/sound.c). */
bool voices_busy(void);

/* FM voices (2026-12-23): instrument voices, Logo's 17 .. 16+FM_VOICES,
 * numbered 0..FM_VOICES-1 here. Each plays its instrument (a ROM patch
 * on the X16, 0..FM_PATCHES-1), which has its own envelope; the platform
 * only times the note. A port without FM sets FM_VOICES to 0.
 * fmv_instrument: the instrument, for the next note. fmv_volume: 0-63.
 * fmv_pan: as voice_pan. fmv_start: MIDI note midi (FM_MIDI_LO ..
 * FM_MIDI_HI, 60 is middle C) plus frac 64ths of a semitone (0-63), let
 * go after ticks 60ths (0: held until fmv_release). fmv_busy: true
 * until the note is let go (its instrument's release may sound on). On
 * the X16: the YM2151's channels through the ROM's audio bank
 * (x16/voicefm.s), the note's end by voiceirq.s. PLAY and BGPLAY have
 * channels of their own: FM_CHANNEL, FM_BG_CHANNEL. fmv_levels: before
 * a song plays, note each instrument's own levels, so the song's notes
 * can have volumes of their own. fmv_level: the volume the note
 * sounding has (0-63; 0 when none), for tests. */
#define FM_VOICES   8
#define FM_MIDI_LO  13    /* C#0: the YM2151's lowest key code */
#define FM_MIDI_HI  108   /* C8 */
void fmv_instrument(uint8_t ch, uint8_t patch);
/* an instrument of one's own (2026-12-25): fmv_own, in the ROM's patch
   format (26 bytes: $20 RL/FB/CON, $38 PMS/AMS, then the four operators'
   $40-$F8 registers in register order, M1 M2 C1 C2 each), loaded onto
   channel ch by fmv_own_load as fmv_instrument loads a ROM one */
#define FM_PATCH_BYTES 26
extern uint8_t fmv_own[FM_PATCH_BYTES];
void fmv_own_load(uint8_t ch);
void fmv_volume(uint8_t ch, uint8_t volume);
void fmv_pan(uint8_t ch, uint8_t pan);
void fmv_start(uint8_t ch, uint8_t midi, uint8_t frac, uint16_t ticks);
void fmv_release(uint8_t ch);
bool fmv_busy(uint8_t ch);
void fmv_levels(void);
uint8_t fmv_level(uint8_t ch);
/* the YM2151's LFO (2026-12-23), shared by every FM voice, through one
   call (one resident entry on the X16): FMV_WOBBLE its speed a, in
   wobbles a second (0-52), and wave b (0 saw, 1 square, 2 triangle, 3
   random); FMV_VIBRATO channel a's pitch wobble b (0-7); FMV_TREMOLO
   its volume wobble b (0-3); FMV_PUT channel a's wobble put back after
   an instrument load. Only these make the voices wobble, not an
   instrument's own settings. */
enum { FMV_WOBBLE, FMV_VIBRATO, FMV_TREMOLO, FMV_PUT };
void fmv_lfo(uint8_t op, uint8_t a, uint8_t b);

/* The drum kit (2026-12-23; prims/song.h, prims/voices.c): the ROM's
   FM drums the patterns use are copied into KIT_SLOTS slots, so the
   voices' task can load one onto a kit channel itself (it can't call
   the ROM). fmv_kit_copy copies drum g (25-87) into slot s. kit_sg: each
   slot's drum (0: free); kit_ch: the slot loaded on each of FM channels
   0-5 ($FF: none); kit_dirty: bit c, channel c has a drum the ROM's copy
   of the chip doesn't know about (x16/voices.c puts the ROM's back
   before using the channel). kit_m*: SETDRUM's, up to KIT_MAPS drums
   (kit_mg, 0: free) played on voice kit_mv (0-23) as a song's note of
   kit_mlo, kit_mhi. */
#define KIT_SLOTS 10
#define KIT_MAPS 12
#define KIT_CHANNELS 6
void fmv_kit_copy(uint8_t s, uint8_t g);
extern volatile uint8_t kit_sg[KIT_SLOTS], kit_ch[KIT_CHANNELS], kit_dirty,
    kit_mg[KIT_MAPS], kit_mv[KIT_MAPS], kit_mlo[KIT_MAPS], kit_mhi[KIT_MAPS];
/* the LFRQ register for each speed 0-52: the nearest of (16 + low 4
   bits) << top 4 bits, 52.9 Hz at 255 (MAME's ym2151), worked out
   once (x16/lfo.c and the host's sound log) */
#define FM_WOBBLE_LFRQ {0, 163, 179, 188, 195, 199, 204, 208, 211, 213, 215, 218, 220, 222,\
        224, 226, 227, 228, 229, 230, 231, 233, 234, 235, 236, 237, 238, 240,\
        240, 241, 242, 242, 243, 243, 244, 245, 245, 246, 246, 247, 247, 248,\
        249, 249, 250, 250, 251, 252, 252, 253, 253, 254, 254}

/* ---- platform info --------------------------------------------------- */
const char *hal_platform_name(void);
/* VERA firmware version, or 0.0.0 on host; returns true if FX available */
bool hal_vera_version(uint8_t *major, uint8_t *minor, uint8_t *patch);

#endif /* HAL_H */
