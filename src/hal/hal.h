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

/* ---- console (ASCII; '\n' is newline) --------------------------------
 * x16-kit/console (console.h): output, keys, the line editor, the
 * layouts (TEXTSCREEN SPLITSCREEN FULLSCREEN), MORE; Logo's settings in
 * src/console_config.h. On the host, hal_host.c gives the same names
 * (stdin, stdout), with the kit's console_text.c. The rest is Logo's: */
#include "console.h"
/* set by the REPL while it reads a line at the top level (nothing
   running): only then may con_readline return CON_EVENT */
extern uint8_t con_wake;
/* Has the user asked to stop the running program (STOP key: Ctrl+C or
   Pause/Break on the X16; Ctrl+C on the host)? Clears the request and
   any keys typed. */
bool hal_stop_key(void);
/* Command-line history: the line `back` lines ago (0: the last) into
   buf, NUL-ended (max must be at least 256; lines are kept up to 255
   characters); its length, or -1 if there aren't that many. Provided by
   the core (core/history.c): the console's CON_HISTORY. */
int  con_history(uint8_t back, char *buf, uint16_t max);
#define CON_MORE_COLS con_more_cols
#define CON_MORE_ROWS con_more_rows

/* ---- files ------------------------------------------------------------
 * Text files, up to HAL_FILES open at once, each reading or writing.
 * Names are relative to the program's directory, e.g. "LOGOLIB/MAP.LG"
 * (X16: next to LOGO.PRG; host: under $LOGO_FSROOT, default "lib"), at
 * most HAL_NAME_MAX characters with SETPREFIX's folder: the X16's DOS
 * takes 255 in all, and the X16 HAL adds "@:" and ",S,W" (2026-12-31,
 * Tim: as long as the DOS allows, so no file is out of reach; 40 before). Mode 'r' reads, 'w' writes (replacing
 * the file), 'a' adds to its end, 'u' reads and writes (OPENUPDATE: the
 * file is made if it isn't there, and the position starts at its end).
 * A file has one position, counted in bytes from 0, for reading and
 * writing alike. Bytes are read as they are (hal_fgetc: any of 0-255);
 * hal_freadline ends a line at '\n' or '\r'. X16 cartridge build: a file to read
 * that isn't on the drive may come from the cartridge (x16/file.c). */
#define HAL_FILES    6   /* Tim, 2026-12-11; X16: logical files 4-9 */
#define HAL_NAME_MAX 248
/* the core's copy of the name stream handle h was opened with (with
   SETPREFIX's folder), into buf (256 bytes), its length; 0 if h isn't a
   stream (prims/streams.c). The X16 HAL opens a file again with it after
   the drive closed it at its end (x16/filepos.c), so it keeps no copy. */
uint8_t file_path(int8_t h, char *buf);
int8_t hal_fopen(const char *name, char mode);   /* handle, or -1        */
int    hal_freadline(int8_t h, char *buf, uint16_t max); /* like con_readline;
                                     a longer line is cut, HAL_LONG added */
#define HAL_LONG 0x4000   /* hal_freadline, ED_OP_READLINE: it didn't fit */
int    hal_fgetc(int8_t h);           /* next character, -1 at the end    */
bool   hal_feof(int8_t h);            /* nothing more to read             */
bool   hal_fputc(int8_t h, char c);   /* '\n' ends a line; false: error   */
uint8_t hal_fclose(int8_t h);         /* how writing went (below); ignores
                                         -1 and closed handles (0)        */
bool   hal_fdelete(const char *name); /* ERASEFILE; false: wasn't there   */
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
/* (x16-kit/console: con_more_cols, con_more_rows: 40 x 29 or 80 x 59;
   con_more_start, con_more_end (the REPL: at each prompt, after an
   error), con_more_pass, con_more_stopped) */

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

/* ---- the editor's screen (EDIT): x16-kit/edit's ed_screen, ed_row,
 * ed_cursor (edit.h, included at the end; Logo's settings in
 * src/edit_config.h). X16: code bank 21 (call from there). */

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
   assembly addresses it with 2-byte zero-page instructions, or it is
   one of the evaluator's busiest); ZEROPAGE_DATA the same for one with
   a starting value. 2026-12-29: every variable Logo keeps there is
   named so, not left to the compiler, so Forth's core (make
   LOGO_FORTH=1, 58 bytes of zero page) can't push any out; with the
   kits' GFX_ZP and CON_ZP (gfx_config.h, console_config.h) they are
   32 bytes. */
#if defined(HAL_X16)
#define ZEROPAGE __attribute__((section(".zp.bss")))
#define ZEROPAGE_DATA __attribute__((section(".zp.data")))
#else
#define ZEROPAGE
#define ZEROPAGE_DATA
#endif

#if defined(HAL_X16)
#define MEM_WINDOW ((volatile uint8_t *)0xA000)
#else
extern uint8_t *hal_host_window;
#define MEM_WINDOW (hal_host_window)
#endif

/* ---- graphics -----------------------------------------------------------
 * x16-kit/gfx (its gfx.h has the routines and what they do): 320x240 in
 * 256 colours or 640x480 in 4, the same code on both platforms (the
 * host's VRAM is gfx_host.c's array), so the tests' screen checksums
 * compare them. X16 Logo's banks for it, and its hooks (the console
 * follows a mode change; the 640x480 module may be left out), are in
 * src/gfx_config.h. X16: gfx_plot, gfx_line, gfx_clear, gfx_set_mode ...
 * may be called from anywhere; the fill helpers (gfx_read, gfx_span,
 * gfx_scan, gfx_leaves, gfx_solid) are in FILL's bank 13: call them
 * from there. */
#include "gfx.h"

/* The mouse and joysticks: x16-kit/input (its input.h has the calls and
   what they do; Logo's settings src/input_config.h). Logo's own here
   (MOUSEPOS BUTTONP BUTTON CLICKPOS JOYSTICK: prims/input.c):
   mouse_get, the mouse as the kit's mouse_read has it, its pointer and
   sampling turned on by the first call (over the text screen's cells,
   so x, y are the graphics screen's pixels); joy_get, the kit's
   joy_read. X16: code bank 15. Host: a mouse that doesn't move, from
   LOGO_MOUSE="x y buttons" (default the centre, as the X16's pointer
   starts; buttons also make one press there), and LOGO_JOY="n held"
   for one connected joystick (host/hal_host.c). */
#include "input.h"
void mouse_get(struct mouse_state *m, bool take_click);
bool joy_get(uint8_t n, uint16_t *held);


/* ---- turtle sprites -------------------------------------------------- */
/* x16-kit/turtle's (its turtle_sprite.h has the calls and what they do;
   Logo's VRAM places and WHEN [touching]'s note: src/turtle_config.h).
   X16: resident (x16/sprite.c starts them, with SELFTEST.PRG's arrow).
   Host: the kit's stand-in, which the screenshots read (hal_host.c). */
#include "turtle_sprite.h"

/* ---- sound (VERA PSG) ------------------------------------------------
 * x16-kit/psg (its psg.h has the routines and what they do): snd_tone,
 * snd_off, the background queue (BGTONE: snd_bg_add, snd_bg_busy,
 * psg_bg_quiet) played by a 60 Hz task, and the test builds' checksum
 * of every PSG register write, printed as "sound XXXXXXXX" after a run so
 * golden tests check sound on both builds. Logo's settings for it
 * (bank 11, the queue's golden RAM, SND_BG_VOICE 14) are
 * src/psg_config.h. X16: call them from bank 11 or through FARV. On the
 * host the queue plays only while hal_wait_ticks waits, one tick at a
 * time (psg_host_tick). snd_quiet empties both background queues and
 * silences the voices (x16/sndbank.c, host/hal_host.c). */
#include "psg.h"
void snd_quiet(void);
void sound_stop_all(void);   /* snd_quiet from any bank (far.c): the STOP key */

/* ---- sound (YM2151 FM) ----------------------------------------------
 * x16-kit/fm (its fm.h has the routines and what they do): the ROM's
 * audio bank (PLAY's note string in X16 BASIC FMPLAY notation, its
 * instruments), and BGPLAY's queue of key codes played by a 60 Hz task
 * on FM_BG_CHANNEL (6: Logo voice 23). Logo's settings for it (bank 11,
 * golden RAM) are src/fm_config.h. Logo's own here: PLAY's channel, and
 * fm_play, fm_patch_load, fm_stop on it (x16/sndbank.c; the host logs
 * them with LOGO_TRACE_SND). A port without FM can make these do
 * nothing. */
#include "fm.h"
#define FM_CHANNEL   7   /* Logo voice 24 (the voices below take 17-22) */
void fm_play(uint8_t len);
void fm_patch_load(uint8_t patch);
void fm_stop(void);
/* fm_chosen: 1 once INSTRUMENT has chosen PLAY's and BGPLAY's
   instrument (prims/voices.c), else the first PLAY or BGPLAY loads the
   piano (prims/sound.c). Golden RAM on the X16 ($04F0), cleared by
   hal_init: INSTRUMENT is in BANK_VOICES, PLAY in BANK_SOUND. */
#if defined(HAL_X16)
#define fm_chosen (*(volatile uint8_t *)0x04F0)
#else
extern volatile uint8_t fm_chosen;
#endif

/* ---- voices (the sound engine, stage 1: 2026-12-23) -----------------
 * Voices that play in the background, each with its own wave, volume,
 * speakers and envelope, stepped once a frame (60 Hz): x16-kit/psg's
 * voice_* (its psg.h has the calls and what they do), Logo's 1..16,
 * numbered 0..VOICES-1 there; and x16-kit/fm's instrument voices,
 * fmv_* (fm.h), Logo's 17..24, its channels 0..FM_VOICES-1. Logo's
 * settings for them (code bank 22, the song's FADE, the drum kit's
 * hook) are src/psg_config.h and src/fm_config.h. The portable part
 * (prims/voices.c) works out pitches and the envelope's rates; the kit
 * steps them. On the host, psg_host.c and fm_host.c step them in
 * hal_wait_ticks, logged with LOGO_TRACE_SND. A port without FM sets
 * FM_VOICES to 0. TONE and BGTONE have voices of their own:
 * TONE_VOICE, SND_BG_VOICE; PLAY and BGPLAY channels of their own:
 * FM_CHANNEL, FM_BG_CHANNEL.
 *
 * Logo's own, over both and the song (x16/voices.c, bank 22; host:
 * hal_host.c): voices_quiet, every voice silent and free now, and no
 * song; voices_busy, true while any voice (PSG or FM) sounds, its
 * release included, or a song plays: SOUNDP (prims/sound.c), reached
 * from bank 11 through voices_busy_far (x16/sound.c). Songs and the
 * drum kit are x16-kit/song's (prims/song.h; src/song_config.h). */
void voices_quiet(void);
bool voices_busy(void);

/* ---- platform info --------------------------------------------------- */
const char *hal_platform_name(void);
/* VERA firmware version, or 0.0.0 on host; returns true if FX available */
bool hal_vera_version(uint8_t *major, uint8_t *minor, uint8_t *patch);

/* x16-kit/edit: the editor (EDIT, EDITFILE) and its screen; last, as its
   settings (edit_config.h) use this file's names */
#include "edit.h"

#endif /* HAL_H */
