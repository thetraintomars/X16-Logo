/* fsys.h — what the Forth prototype's system banks (1-3) share. */
#ifndef FSYS_H
#define FSYS_H

#include <stdint.h>

extern uint16_t state, tin; /* cells: STATE and >IN give their addresses */
extern uint8_t cp_idx, def_idx;
extern uint16_t nwords, nnames, cp, kernel_top, dp, base_addr;
extern uint16_t def_word, def_xt, def_cp, def_nnames;
/* CREATE's newest word, for DOES>: its index (NO_WORD if the newest
   word isn't CREATE's), its code bank (an xt's index) and its rts */
#define NO_WORD 0xFFFF
extern uint16_t cr_word, cr_rts;
extern uint8_t skip; /* [IF] [ELSE]: levels of [IF] being skipped */
extern uint16_t abortq_a, abortq_n; /* ABORT"'s message, for on_error */
extern uint8_t cr_idx;

/* The words written in C, by number: below S2_FIRST in bank 1
   (sys_dispatch: the interpreter's own words, control structures),
   S2_FIRST to 63 in bank 2 (sys_dispatch2: INCLUDED and the like),
   S4_FIRST to 127 in bank 4 (sys_dispatch4: words that define words or
   parse strings, and the String words), S3_FIRST to 191 in bank 3
   (sys_dispatch3: the rest), S5_FIRST to 223 in bank 5 (sys_dispatch5:
   the File Access words), from S6_FIRST in bank 6 (sys_dispatch6: the
   X16's own words). f_sys picks the bank from the number. */
enum {
    S_COLON, S_SEMI, S_LITERAL, S_IF, S_ELSE, S_THEN, S_BEGIN, S_UNTIL,
    S_AGAIN, S_WHILE, S_REPEAT, S_DO, S_QDO, S_LOOP, S_PLOOP, S_LEAVE,
    S_EXIT, S_RECURSE, S_PAREN, S_BACKSLASH, S_LBRACKET, S_RBRACKET,
    S_COMPILEC, S_BIF, S_BELSE, S_BTHEN, S_CASE, S_OF, S_ENDOF, S_ENDCASE,
    S_NONAME, S_AHEAD, S_CSPICK, S_CSROLL,
    S_POSTPONE_RT, /* (postpone): no name, compiled by POSTPONE */
    S1_END_
};
#define S4_FIRST 64
enum {
    S_CONSTANT = S4_FIRST, S_VARIABLE, S_CREATE, S_DOES, S_TICK, S_BTICK,
    S_CHAR, S_BCHAR, S_DOTQ, S_DOTPAREN, S_SQUOTE, S_ABORTQ, S_EVALUATE,
    S_POSTPONE, S_VALUE, S_TO, S_DEFER, S_IS, S_ACTIONOF, S_CQUOTE,
    S_SBQUOTE, S_BUFFER, S_MARKER, S_BCOMPILE, S_2VALUE, S_2CONSTANT,
    S_2VARIABLE, S_2LITERAL, S_MTRAILING, S_BLANK, S_CMOVE, S_CMOVEUP,
    S_COMPARE, S_SEARCH, S_SLITERAL, S_REPLACES, S_SUBSTITUTE, S_UNESCAPE,
    S_SYNONYM,
    S4_END_
};
/* bank 2's: INCLUDE-FILE and the rest (sys2.c), reached straight from
   f_sys, without going through bank 5: each bank crossing costs 6502
   stack, and an included file's lines run inside them */
#define S2_FIRST 48
enum {
    S_INCLUDEFILE = S2_FIRST, S_INCLUDED, S_REQUIRED, S_INCLUDE, S_REQUIRE,
    S2_END_
};
_Static_assert(S1_END_ <= S2_FIRST, "bank 1's words overlap bank 2's");
_Static_assert(S2_END_ <= S4_FIRST, "bank 2's words overlap bank 4's");
_Static_assert(S4_END_ <= 128, "bank 4's words overlap bank 3's");
#define S3_FIRST 128
enum {
    S_DOT = S3_FIRST, S_UDOT, S_DDOT, S_DOTS, S_CR, S_SPACE, S_SPACES,
    S_TYPE, S_ALLOT, S_COMMA, S_CCOMMA, S_HERE, S_IMMEDIATE, S_DECIMAL,
    S_HEX, S_WORDS, S_BYE, S_DEPTH, S_ABORT, S_TOBODY,
    S_DOES_RT, /* (does): no name; resident.s's r_does runs it */
    S_THROW, S_LTNUM, S_NUM, S_NUMS, S_NUMGT, S_HOLD, S_HOLDS, S_SIGN,
    S_DOTR, S_UDOTR,
    S_ABORTQ_RT, /* (abort"): no name, compiled by ABORT" */
    S_DEFERSTORE, S_DEFERFETCH, S_COUNT, S_QUIT, S_2FETCH, S_2STORE, S_FILL,
    S_ERASE, S_MOVE, S_SOURCE, S_WORD, S_FIND, S_TONUMBER, S_KEY, S_ACCEPT,
    S_ENVQ, S_PICK, S_ROLL, S_PAD, S_UNUSED, S_PARSE, S_PARSENAME,
    S_SOURCEID, S_REFILL, S_SAVEINPUT, S_RESTOREINPUT, S_MARKER_RT,
    S_DDOTR, S_MSTARSLASH, S_KEYQ, S_TIMEDATE,
    S3_END_
};


/* bank 1's helpers for bank 4 (main.c's stubs into sys.c) */
void b1_c8(uint8_t b);
void b1_c_lit(uint16_t v);
void b1_c_call(uint16_t xt);
void b1_pk_clear(void);
uint8_t b1_need_name(const char **s);
uint8_t b1_parse_to(char delim, const char **s);
void b1_code_room(uint16_t room);
void b1_undefined(const char *s, uint8_t len); /* never returns */
void b1_c_word(void);                          /* compile the word in hd */
void sys4_far(uint8_t id);                     /* into bank 4 */
void sys5_far(uint8_t id);                     /* into bank 5 */
void sys6_far(uint8_t id);                     /* into bank 6 */
uint8_t b7_gfx_read(int16_t x, int16_t y);     /* x16-kit/gfx's, in bank 7 */
void sys2_far(uint8_t id);                     /* into bank 2's words */
extern uint8_t cs_n; /* control structures open while compiling */

/* main.c: REFILL and SOURCE-ID */
uint8_t refill(void);
extern uint16_t src_id, src_addr;
extern uint16_t sub_head; /* REPLACES's newest name, in data space (sys4.c) */
extern uint16_t inc_head; /* INCLUDED's newest name, likewise (sys5.c) */
uint8_t b5_file_refill(void); /* REFILL from the file being included */
/* files (sys5.c): fileids FIRST_LFN to FIRST_LFN + NFILES - 1 */
#define FIRST_LFN 4
#define NFILES 6
extern uint8_t f_open[NFILES];

extern uint32_t line_pos;         /* where the line being included starts */
uint8_t b5_file_restore(uint32_t pos); /* RESTORE-INPUT in a file */
uint16_t d_peek16(uint16_t a);

/* main.c: the headers (in bank HDR_BANK), and the way into bank 2 */
int16_t find(const char *s, uint8_t len);   /* fills hd */
uint16_t add_header(const char *s, uint8_t len, uint16_t xt, uint8_t flags,
                    uint16_t val, uint8_t ilen);
void hdr_get(uint16_t i);                   /* fills hd */
void hdr_flags(uint16_t i, uint8_t set, uint8_t clear);
uint8_t hdr_name(uint16_t i);               /* fills hname */
void words_far(void);
void init_far(void);
void on_error_far(void);
void sys3_far(uint8_t id);
uint16_t data_take(uint16_t n);
void push(uint16_t v);
uint16_t pop(void);

/* sys2.c (bank 2) */
void print_n(int32_t v);
void print_u32(uint32_t u, uint8_t neg);
void words(void);

_Static_assert(S_DOES_RT == 148, "forth.inc's S_DOES_RT is out of step");
_Static_assert(S3_END_ <= 192, "bank 3's words overlap bank 5's");
#define S5_FIRST 192
enum {
    S_OPENFILE = S5_FIRST, S_CREATEFILE, S_CLOSEFILE, S_READFILE, S_READLINE,
    S_WRITEFILE, S_WRITELINE, S_FILEPOSITION, S_FILESIZE, S_REPOSITIONFILE,
    S_RESIZEFILE, S_DELETEFILE, S_RENAMEFILE, S_FILESTATUS, S_FLUSHFILE,
    S5_END_
};
_Static_assert(S5_END_ <= 224, "bank 5's words overlap bank 6's");
/* bank 6's: the X16's own words (sys6.c) */
#define S6_FIRST 224
enum {
    S_LORES = S6_FIRST, S_HIRES, S_SETRES, S_RES, S_CLEAN, S_SETPIXEL, S_PIXEL,
    S_LINE, S_SETPALETTE, S_PALETTE, S_SETHIRESCOLORS, S_SETDITHER,
    S_TEXTSCREEN, S_SCREENSUM,
    S6_END_
};

#endif
