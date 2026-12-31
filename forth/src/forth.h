/* forth.h — the Forth prototype's shared declarations. Keep the
   constants in step with forth.inc. */
#ifndef FORTH_H
#define FORTH_H

#include <stdint.h>

/* The banks. Forth's core (the interpreter, the compiler, the C words,
   the headers' routines, the kernel, data space, the headers) has the
   numbers below in FORTH.PRG; X16 Logo's build (FORTH_IN_LOGO) has its
   own, from logo_forth_banks.h (forth.inc likewise). The core's code
   names its own sections (.fsys1 ..., forth.ld), so the linker script
   puts it in these banks. */
#if defined(FORTH_IN_LOGO)
#include "logo_forth_banks.h"
#else
#define SYS_BANK 1      /* the interpreter and compiler */
#define SYS2_BANK 2     /* start-up, number printing, error messages */
#define SYS3_BANK 3     /* the words written in C that don't compile */
#define SYS4_BANK 4     /* the compiling words that define or parse */
#define SYS5_BANK 5     /* the File Access word set */
#define SYS6_BANK 6     /* the X16's own words: graphics (later the turtle), x16-kit/gfx */
#define VOICE_BANK 7    /* the sound engines: x16-kit/psg's and fm's voices, song's drum kit */
#define SYS8_BANK 8     /* the sound words, with psg's tones and fm's PLAY (sys8.c) */
#define SYS9_BANK 9     /* the song words, with x16-kit/song's drum names (sys9.c); some sprite words (sprite9.c) */
#define SONG_PLAYER_BANK 10 /* x16-kit/song's player, its task and the patterns' store */
#define SYS11_BANK 11   /* the turtle words, with x16-kit/turtle's engine (sys11.c) */
#define IMAGES_BANK 12  /* data: the turtle's sprite images (x16-kit/turtle's TURTLES.BIN) */
#define HIRES_BANK 13   /* x16-kit/gfx's 640x480 (gfx_config.h) */
#define SYS16_BANK 16   /* the sprite words, x16-kit/sprite's motion and the moving turtles (sys16.c, tmotion.c) */
#define EDIT_BANK_ 14   /* x16-kit/edit: the editor and its screen (edit_config.h) */
#define GFX2_BANK 15    /* x16-kit/gfx's fill side (flood, text, polygons, rectangles) */
#define FILES_BANK 17   /* the file system's words with x16-kit/dos (dos17.c); several turtles (x16-kit/turtle) */
#define SYS18_BANK 18   /* EDIT's words (edit18.c), over x16-kit/edit in bank 14; the headers' routines (hdr18.c) */
#define FAR_BANK 17     /* far memory's words (far17.c, with FILES_BANK's) */
#define DICT0 19        /* the first code bank: xt bank index 0 */
#define NDICT 8         /* code banks DICT0 .. DICT0+7 */
#define DATA_BANK 27    /* data space, $A000-$FFFF: banks 27-29, a page of 8 KB each */
#define HDR_BANK 30     /* the word headers' fields (main.c's struct htab) */
#define NAME_BANK 31    /* and their names */
#define HASH_BANK 32    /* and the names' hash: bucket heads, each word's next (hdr18.c) */
#define FIXED_BANKS 33  /* banks 0-32 are these; the rest are handed out (fbank.c) */
#define NBANKS 19       /* banks 1-19 come from FORTH.BNK (19: the kernel) */
#endif
#define CODE_END 0xBFFC /* a code bank's last byte + 1 */

#ifndef RAM_BANK
#define RAM_BANK (*(volatile uint8_t *)0x00)
#endif

/* errors: 1-5 come from the assembly (forth.inc) */
#define ERR_LOOPS 1
#define ERR_DIV0 2
#define ERR_RSTACK 3
#define ERR_DSOVER 4
#define ERR_DSUNDER 5
#define ERR_UNDEF 6     /* err_name holds the word */
#define ERR_CONLY 7     /* err_name */
#define ERR_STRUCT 8    /* err_name */
#define ERR_DEFLONG 9
#define ERR_CODEFULL 10
#define ERR_NONAME 11
#define ERR_DATAFULL 12
#define ERR_DICTFULL 13
#define ERR_ABORT 14
#define ERR_NAMELONG 15
#define ERR_NOTCREATE 16 /* DOES> or >BODY on a word CREATE didn't make */
#define ERR_STRLONG 17  /* S" at the prompt, EVALUATE */
#define ERR_THROW 18    /* THROW of f_throw's number (forth.inc) */
#define ERR_PICTURE 19  /* the pictured number's buffer is full */
#define ERR_ABORTQ 20   /* ABORT": its message is at abortq_a, abortq_n */
#define ERR_NOTVALUE 21 /* TO on a word VALUE didn't make (err_name) */
#define ERR_NOTDEFER 22 /* IS or ACTION-OF on a word DEFER didn't make */
#define ERR_DEFERUNSET 23 /* a DEFER word run before IS gave it an action */
#define ERR_QUIT 24     /* QUIT: back to the prompt, the data stack kept */
#define ERR_DATAUNDER 25 /* a negative ALLOT past the start of data space */
#define ERR_RANGE 26    // a result too big for its cells (M*/)
#define ERR_NOFILE 27   /* no such file */
#define ERR_FILEIO 28   /* any other file error */
#define ERR_NOINCLUDE 29 /* INCLUDED couldn't open err_name */
#define ERR_SONG 30     /* PATTERN ...: a mistake in a pattern, too many, or no room */
#define ERR_FENCE 31    /* a turtle move FENCE (or the limit) refuses */
#define ERR_SPRITE 32   /* SPRITE-LOAD: no room left in VRAM for images */
#define ERR_FARADDR 33  /* FAR@ ... FAR-FILL: no such bank (resident.s r_ferr) */
#define ERR_STOP 34     /* the STOP key, Ctrl+C or Pause/Break (resident.s r_keyhdl) */
#define ERR_NOTARRAY 35 /* ITEM@ ... inside Logo: not a Logo array (lforth31.c) */
#define ERR_ITEM 36     /* ITEM@ ...: no such member, or not a whole number */
#define ERR_LAST 36     /* resident.s's err_std has one code for each */

/* header flags */
#define F_IMM 1         /* runs while compiling */
#define F_INLINE 2      /* copy h_ilen bytes of its code, not call it */
#define F_CONLY 4       /* only inside a definition */
#define F_LIT 8         /* compiles as the literal h_val */
#define F_HIDDEN 16     /* being defined */
#define F_SYS 32        /* in C: h_val is its sys_dispatch number */
#define F_VALUE 64      /* VALUE: h_val is its cell's address, for TO */
#define F_DEFER 128     /* DEFER: its code can be changed by IS */

/* Data space: the data bank, or with FORTH_DATA_LOW (to measure what
   the bank costs) 8 KB of ordinary RAM */
#if defined(FORTH_DATA_LOW)
extern uint8_t data_low[8192];
#define DATA_START ((uint16_t)(uintptr_t)data_low)
#define DATA_END (DATA_START + 8192u)
#else
/* 24 KB, $A000-$FFFF: page p (0-2, address bits 15-13 less 5) is bank
   DATA_BANK + p, seen at $A000 (resident.s r_page, main.c d_peek) */
#define DATA_START 0xA000u
#define DATA_END 0x10000UL
#endif

/* the header banks: MAXW words' fields in HDR_BANK, NAMES bytes of
   names in NAME_BANK, each up to CODE_END like every bank (bankload.h's
   signature is past it) */
#define MAXW 1000
#define NAMES (CODE_END - 0xA000)
#define NAMEMAX 31      /* the longest name (Forth 2012: at least 31) */
#define TIBMAX 160
/* The top of data space, which ALLOT and the rest never reach: PAD
   (PAD_SIZE bytes; Forth 2012 asks for at least 84), from DATA_TOP, so
   PAD is HERE + UNUSED; then, to the end, the system's transient
   buffers, whose addresses Forth is given (so they are data space's,
   read with d_peek; in resident RAM until 2026-12-29, room for Forth
   inside Logo): S"'s two at the prompt (sys4.c), the pictured number
   (sys3.c), DOS-MESSAGE's text (dos17.c). */
#define PAD_SIZE 84
#define SBUF 80         /* each S" buffer */
#define HOLD_MAX 40     /* the pictured number (Forth 2012: at least 2 * 16 + 2) */
#define DOSMSG_MAX 48
#define DOSMSG_ADDR ((uint16_t)(DATA_END - DOSMSG_MAX))
#define HOLD_ADDR ((uint16_t)(DOSMSG_ADDR - HOLD_MAX))
#define SBUF_ADDR(n) ((uint16_t)(HOLD_ADDR - 2 * SBUF + (n) * SBUF))
#define PAD_ADDR ((uint16_t)(SBUF_ADDR(0) - PAD_SIZE))
#define DATA_TOP PAD_ADDR

/* resident.s */
/* the data stack's bytes (forth.inc FSTACK_SIZE, DS_SPARE: 72 and 8, 28
   cells). In zero page, X the top's address; with FORTH_DS_ABS (inside
   X16 Logo, 2026-12-29) in ordinary RAM, X the top's offset in f_stack:
   a cell is at DS_BASE + X either way (DS_BASE 0 or f_stack), and DSP0
   and DS_LOW are values of X. */
#if defined(FORTH_IN_LOGO) && !defined(FORTH_DS_ABS)
#define FORTH_DS_ABS 1
#endif
#define FSTACK_SIZE 72
#define DS_SPARE 8
extern uint8_t f_stack[FSTACK_SIZE];
#if defined(FORTH_DS_ABS)
#define DS_BASE ((uint16_t)(uintptr_t)f_stack)
#define DS_X0 0 /* what X counts from */
#else
#define DS_BASE 0
#define DS_X0 ((uint8_t)(uintptr_t)f_stack)
#endif
#define DS_CELL(x) (*(volatile uint16_t *)(uintptr_t)(DS_BASE + (x))) /* the cell at X = x */
extern uint8_t f_dsp, f_lsp, f_err;
extern uint16_t f_throw;  /* THROW's number, with ERR_THROW */
extern const int8_t err_std[ERR_LAST]; /* resident.s: each error's Forth 2012 code */
#define DSP0 ((uint8_t)(DS_X0 + FSTACK_SIZE - DS_SPARE)) /* an empty stack */
#define DS_LOW ((uint8_t)(DS_X0 + DS_SPARE)) /* the most it may hold */
/* The STOP key (resident.s, 2026-12-30): forth_stop_on hooks the
   KERNAL's key handler ($032E), which sees each key from the keyboard's
   interrupt, and on Ctrl+C or Pause/Break sets f_lim to $FF. f_lim is
   the low limit the stack check at each loop's back edge compares X
   with (sys.c c_check), normally DS_LOW, so the next pass of any loop
   fails the check and r_ds_err stops the word (ERR_STOP, f_lim back to
   DS_LOW); MS, KEY and the program's waits test it too (forth_stopped).
   forth_stop_off puts the old handler back (at the program's end), and
   forth_stop_clear forgets a press (at each new line, each call from
   X16 Logo). */
extern uint8_t f_lim;
void forth_stop_on(void);
void forth_stop_off(void);
void forth_stop_clear(void);
#define forth_stopped() (f_lim == 0xFF)
uint8_t forth_execute(uint16_t xt);
uint8_t f_guard(void (*fn)(void));
__attribute__((noreturn)) void f_abort(uint8_t err);
extern char f_sys[], f_x16[], r_farcall[], r_rs_chk[], r_stop_chk[], r_ds_err[], r_does[];
extern uint8_t lp_clo[];

/* kernel.s (bank DICT0) */
extern char k_start[], k_end[];

/* main.c (resident) */
struct hdr {            /* one word's header, as find() gives it */
    uint16_t xt, val;
    uint8_t flags, ilen;
};
extern struct hdr hd;
/* the names' hash (resident.s r_hash: hname's first len characters,
   any case, folded to a bucket 0-255; r_find walks that bucket), and
   hdr18.c's upkeep, through main.c's stubs: the buckets empty at the
   start, and trimmed of forgotten words when nwords goes down (MARKER,
   a definition taken back after an error) */
uint8_t r_hash(uint8_t len);
void b18_hash_init(void);
void b18_hash_trim(void);
extern char hname[NAMEMAX + 1]; /* a name, for find(), hdr_name() */
/* fcon.c (resident): every character printed, through x16-kit/console;
   the prompt's line into tib; the console at the start */
void f_putc(uint8_t c);
/* fbank.c (resident): the bank allocator; bank_alloc gives the first of
   n free banks in a row, 0 if there aren't */
extern uint8_t bank_top;
void bank_init(void);
uint8_t bank_alloc(uint8_t n);
void bank_free(uint8_t first, uint8_t n);
uint8_t banks_free(void);
uint8_t forth_edit_bank(void);
/* and far memory: FAR-BUFFER:'s bytes, a far address b * 8192 + offset
   (bank b), or with its high 16 bits 0 an ordinary address (far17.c) */
extern uint8_t far_hb, far_end; /* the next free byte: bank far_hb, offset far_ho */
extern uint16_t far_ho;
extern uint8_t bank_used[]; /* (32 bytes in fbank.c; inside X16 Logo src/forth/lforth.c's 1) */
void b_far_back(uint8_t hb, uint16_t ho); /* MARKER's: far memory back to there (fcore.c's stub) */
void user_line(void);
void forth_con_init(void);
extern char tib[TIBMAX];
extern uint8_t tlen;
extern uint8_t bye_flag;
extern char err_name[32];
uint8_t cb_peek(uint8_t bank, uint16_t a);
void cb_poke(uint8_t bank, uint16_t a, uint8_t v);
void cb_copy(uint8_t to, uint8_t from, uint16_t a, uint16_t n);
uint8_t d_peek(uint16_t a);
void d_poke(uint16_t a, uint8_t v);

/* sys.c (bank SYS_BANK) */
void sys_dispatch(uint8_t id);
void interp_line(void);
/* sys2.c (bank SYS2_BANK) */
void sys_init(void);
void on_error(void);
/* sys4.c (bank SYS4_BANK): the words numbered from S4_FIRST */
void sys_dispatch4(uint8_t id);
/* sys2.c (bank SYS2_BANK): the words numbered from S2_FIRST */
void sys_dispatch2(uint8_t id);
/* sys6.c (bank SYS6_BANK), sys8.c (SYS8_BANK), sys9.c (SYS9_BANK): the
   X16's words, by f_x16's numbers (fsys.h) */
void sys_dispatch6(uint8_t id);
void sys_dispatch8(uint8_t id);
void sys_dispatch9(uint8_t id);
void sys_dispatch11(uint8_t id);
void sys_dispatch16(uint8_t id);
/* sys5.c (bank SYS5_BANK): the words numbered from S5_FIRST */
void sys_dispatch5(uint8_t id);
/* sys3.c (bank SYS3_BANK): the words numbered from S3_FIRST */
void sys_dispatch3(uint8_t id);

#endif
