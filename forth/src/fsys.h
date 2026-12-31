/* fsys.h — what the Forth prototype's system banks (1-3) share. */
#ifndef FSYS_H
#define FSYS_H

#include <stdint.h>

extern uint16_t state, tin; /* cells: STATE and >IN give their addresses */
extern uint8_t cp_idx, def_idx;
extern uint16_t nwords, nnames, cp, kernel_top, dp, base_addr;
/* two places for data (sys.c, 2026-12-29): data space (banked, 24 KB)
   and the fast area (8 KB of ordinary RAM, fast_mem); dp is the one in
   use (FAST, BANKED), dp_other the other's next byte */
extern uint16_t dp_other;
extern uint8_t dp_fast;
extern uint8_t fast_mem[];
#ifndef FAST_SIZE
#define FAST_SIZE 8192u /* (X16 Logo gives its own: logo_forth_banks.h) */
#endif
#define FAST_START ((uint16_t)(uintptr_t)fast_mem)
#define FAST_TOP ((uint16_t)(FAST_START + FAST_SIZE))
#define DP_TOP (dp_fast ? FAST_TOP : DATA_TOP)
#define DP_START (dp_fast ? FAST_START : DATA_START)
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
   (sys_dispatch3: the rest), from S5_FIRST in bank 5 (sys_dispatch5:
   the File Access words). f_sys picks the bank from the number. The
   X16's own words have numbers of their own, below. */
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
void sys8_far(uint8_t id);                     /* into bank 8 */
void sys9_far(uint8_t id);                     /* into bank 9 */
void sys11_far(uint8_t id);                    /* into bank 11 */
void sys16_far(uint8_t id);                    /* into bank 16 */
/* x16-kit/edit in bank 14 (main.c's stubs), from EDIT's words (edit18.c) */
void edit_word(uint8_t id); /* edit18.c (bank 18): EDIT's words, from sys8.c through b18_edit_word */
int b14_ed_op(uint8_t op, char *p, uint16_t n);
void b14_ed_screen(_Bool on);
extern const char edit_prelude[]; /* edit18.c, in bank 9: EDIT, in Forth */
extern const char help_prelude[]; /* edit18.c, in bank 18: HELP, in Forth */
void sys9s_far(uint8_t id); /* bank 16's sprite words that don't move sprites, into bank 9 */
void b16_sprite_resize(void); /* main.c: the screen mode changed (sys6.c), into bank 16 */
extern uint8_t sprites_up; /* sys16.c: x16-kit/sprite started (by the turtle or the sprite words) */
void b11_turtle_resize(void); /* main.c: the screen mode changed (sys6.c), into bank 11 */
/* main.c: x16-kit/gfx's fill side, in bank 15: the flood (FLOOD, FILLAT), a pixel (PIXEL) */
void b15_gfx_flood(int16_t x, int16_t y, uint8_t pen);
uint8_t b15_gfx_read(int16_t x, int16_t y);
void b15_gfx_rect(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c);
/* and LABEL's text, FILLED's fill; several turtles (x16-kit/turtle's turtle_many.c) */
void b15_gfx_text(int16_t x, int16_t y, const char *s, uint8_t n, uint8_t pen);
void b15_gfx_poly(uint16_t n, uint8_t pen);
void b17_turtle_swap_in(uint8_t n);
void b17_turtles_reset(void);
void b17_turtles_home_all(void);
/* the moving turtles and the turtle words in bank 16 (tmotion.c, through
   main.c's stubs): a word; one of the engine's hooks (turtle_config.h);
   the trails due (forth_trails: with forth_trail_any set, from the
   prompt, MS and KEY) */
void b16_tm_set(int32_t vx, int32_t vy, int32_t s, _Bool follow);
int32_t b16_tm_get(uint8_t k);
enum { TM_PULL, TM_PUSH, TM_NOTE, TM_TURNED, TM_EDGE, TM_STOPALL, TM_CURRENT };
extern uint8_t forth_tm_cur; /* tmotion.c: the current turtle moves (1), by SETSPEED (2) */
void b13_turtle_word(uint8_t id); /* turtle13.c: LABEL FILLED TELL WHO DISTANCE ... */
void b13_gfx_word(uint8_t id); /* gfx13.c: SETXOR FILLRECT LABELAT FILLPOLY */
void b17_dos_word(uint8_t id); /* dos17.c: DIR FILES DIRS (DIR) (CD) DOS DOS-STATUS DOS-MESSAGE */
void far_back(uint8_t hb, uint16_t ho); /* far17.c: MARKER's (b_far_back) */
void far_word(uint8_t id);     /* far17.c (FAR_BANK): (FAR-ALLOT) FAR-UNUSED (FAR@ and the rest: kernel.s) */
void b_far_word(uint8_t id);   /* fcore.c's stub into it */
extern const char far_prelude[]; /* far17.c, in bank 17: FAR-BUFFER:, in Forth */
void b16_tm(uint8_t op);
void forth_trails(void);
extern uint32_t forth_moving, forth_follow;
extern volatile uint8_t forth_trail_any;
extern uint8_t forth_dotn[], forth_dotc[]; /* tmotion.c: SETTRAIL's dots */
void sprites_start(void);          /* sys16.c: the sprite words' start (motion's table) */
void sprite_edge(uint8_t mode);    /* sys16.c: the moving sprites' edge mode */
/* and back: bank 11's aim (x16-kit/turtle turtle_aim_xy), bank 7's trail */
void b11_turtle_aim_xy(int32_t s);
void b7_turtle_trail_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c);
void b7_turtle_edge_line(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c, uint8_t how);
/* FILLED's points (sys11.c: the engine notes them, TURTLE_ON_POINT) */
extern uint8_t forth_poly_on, forth_poly_over;
extern uint16_t forth_poly_n;
void forth_poly_note(int16_t x, int16_t y);
extern uint8_t turtle_on;      /* sys11.c: a turtle word has been used (resident) */
extern uint8_t gfx_on;         /* sys6.c: the graphics screen is on (resident) */
/* main.c: the sound engines in bank 7 (VOICE_BANK) from the sound and
   song words' banks: x16-kit/psg's, fm's and song's (their headers say
   what each does) */
#include <stdbool.h>
void b7_voice_wave(uint8_t v, uint8_t wave, uint8_t width);
void b7_voice_pan(uint8_t v, uint8_t pan);
void b7_voice_shape(uint8_t v, uint8_t peak, uint8_t sustain, uint16_t attack, uint16_t decay,
                    uint16_t release);
void b7_voice_start(uint8_t v, uint16_t freq, uint16_t ticks);
void b7_voice_release(uint8_t v);
bool b7_voice_busy(uint8_t v);
uint8_t b7_voice_level(uint8_t v);
void b7_psgv_quiet(void);
bool b7_psgv_any(void);
void b7_fmv_instrument(uint8_t ch, uint8_t patch);
void b7_fmv_own_load(uint8_t ch);
void b7_fmv_volume(uint8_t ch, uint8_t volume);
void b7_fmv_pan(uint8_t ch, uint8_t pan);
void b7_fmv_start(uint8_t ch, uint8_t midi, uint8_t frac, uint16_t ticks);
void b7_fmv_release(uint8_t ch);
bool b7_fmv_busy(uint8_t ch);
uint8_t b7_fmv_level(uint8_t ch);
void b7_fmv_quiet(void);
bool b7_fmv_any(void);
void b7_fmv_lfo(uint8_t op, uint8_t a, uint8_t b);
bool b7_song_drums(void);
void b7_song_levels(void);
bool b7_song_drum_map(uint8_t g, uint8_t v, uint8_t lo, uint8_t hi);
/* and x16-kit/song's player in bank 10 (SONG_PLAYER_BANK), from the
   song words (sys9.c) */
uint8_t b10_song_find(const char *name, uint8_t n);
const char *b10_song_name(uint8_t p);
uint8_t b10_song_begin(const char *name, uint8_t n, uint8_t ntr, uint8_t steps, bool wide,
                       const uint8_t need[8]);
void b10_song_voice(uint8_t t, uint8_t v);
void b10_song_step(uint8_t t, uint8_t lo, uint8_t hi, uint8_t d);
void b10_song_end(void);
void b10_song_erase(uint8_t p);
void b10_song_pool(const uint8_t *list, uint8_t n);
void b10_song_play(const uint8_t *list, uint8_t n, bool loop);
void b10_song_stop(void);
void b10_song_tempo(uint16_t bpm);
void b10_song_mute(uint8_t v, bool mute);
void b10_song_next(void);
void b10_song_fade(uint16_t t);
uint8_t b10_song_current(void);
uint8_t b10_song_beat(void);
extern uint8_t fm_chosen; /* sys8.c: PLAY's instrument chosen */
void sys2_far(uint8_t id);                     /* into bank 2's words */
extern uint8_t cs_n; /* control structures open while compiling */

/* main.c: REFILL and SOURCE-ID */
uint8_t refill(void);
uint8_t forth_read_line(void); /* the program's: the next line typed into tib (tlen), 0 at the input's end (FORTH.PRG: fmain.c) */
extern uint16_t src_id, src_addr;
extern uint16_t sub_head; /* REPLACES's newest name, in data space (sys4.c) */
extern uint16_t inc_head; /* INCLUDED's newest name, likewise (sys5.c) */
uint8_t b5_file_refill(void); /* REFILL from the file being included */
/* files (sys5.c): fileids FIRST_LFN to FIRST_LFN + NFILES - 1 */
#define FIRST_LFN 4
#define NFILES 6
extern uint8_t f_open[NFILES];
/* a logical file number another part of the program has open: inside
   X16 Logo, Logo's own files (src/hal/x16/file.c in_use, the same
   numbers 4-9), so Forth's OPEN-FILE takes a free one; FORTH.PRG has no
   other */
#if defined(FORTH_IN_LOGO)
extern uint8_t in_use[NFILES];
#define LFN_TAKEN_ELSEWHERE(h) (in_use[h])
#else
#define LFN_TAKEN_ELSEWHERE(h) 0
#endif
/* file names (2026-12-31, Tim: as long as the X16's DOS allows, so no
   file is out of reach): up to FNAME_MAX characters with the folder
   (the DOS takes 255 in all, with "@:" and ",S,W"); the program keeps
   them (FORTH.PRG fmain.c; inside Logo src/forth/lforth.c, in Logo's
   heap, as Logo's C stack and banks are short of room):
     f_namebuf           F_NAMEBUF_SIZE (256) bytes of low RAM (the
                         KERNAL reads names there) where sys5.c builds a
                         DOS string and sends it within one call (inside
                         Logo, Logo's own: hal/x16/file.h DOS_NAME, the
                         REPL line's top half, past tib and ACCEPT's
                         line: neither is in use while a file word runs)
     fname_keep(h, s, n) file h's path, n characters at s (in f_namebuf)
     fname_get(h, buf)   file h's path into buf (NUL-ended), its length
     fname_prefix(dst)   the folder names are taken in, with its /, into
                         dst; its length (0: none; inside Logo,
                         SETPREFIX's folder) */
#define FNAME_MAX 248
#define F_NAMEBUF_SIZE 256
#if defined(FORTH_IN_LOGO)
extern char repl_line[];
#define f_namebuf (repl_line + 256)
#else
extern char f_namebuf[F_NAMEBUF_SIZE];
#endif
#if defined(FORTH_IN_LOGO)
/* one way in for the three (src/forth/lforth.c), for Logo's resident RAM */
uint8_t lf_names(uint8_t op, uint8_t h, char *p, uint8_t n);
#define fname_keep(h, s, n) ((void)lf_names(0, (h), (char *)(s), (n)))
#define fname_get(h, buf) lf_names(1, (h), (buf), 0)
#define fname_prefix(dst) lf_names(2, 0, (dst), 0)
#else
void fname_keep(uint8_t h, const char *s, uint8_t n);
uint8_t fname_get(uint8_t h, char *buf);
uint8_t fname_prefix(char *dst);
#endif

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
    S_FAST, S_BANKED, /* (bank 3 is full: these are bank 5's, sys5.c) */
    S_FARALLOT, S_FARUNUSED, /* far memory's: far17.c, in FAR_BANK */
    S5_END_
};
_Static_assert(S5_END_ <= 256, "bank 5's words run past 255");

/* The X16's own words: a second set of numbers, with stubs of their own
   (lda #id / jsr f_x16 / rts; their headers' value is 256 + id, so the
   interpreter tells them from f_sys's). f_x16 picks the bank: below
   X8_FIRST bank 6 (sys6.c: graphics, later the turtle), below X9_FIRST
   bank 8 (sys8.c: sound), below XS_FIRST bank 9 (sys9.c: songs), below
   X11_FIRST bank 16 (sys16.c: sprites), from X11_FIRST bank 11 (sys11.c:
   the turtle). */
#define X16_ID 256
/* their names and numbers (the arrays are in bank 6, sys6.c); none is
   immediate */
#define X16WORDS(X) \
    X("lores", X_LORES) X("hires", X_HIRES) X("setres", X_SETRES) X("res", X_RES) \
    X("clean", X_CLEAN) X("setpixel", X_SETPIXEL) X("pixel", X_PIXEL) X("line", X_LINE) \
    X("setpalette", X_SETPALETTE) X("palette", X_PALETTE) \
    X("sethirescolors", X_SETHIRESCOLORS) X("setdither", X_SETDITHER) \
    X("textscreen", X_TEXTSCREEN) X("splitscreen", X_SPLITSCREEN) X("fullscreen", X_FULLSCREEN) \
    X("setxor", X_SETXOR) X("fillrect", X_FILLRECT) X("labelat", X_LABELAT) \
    X("fillpoly", X_FILLPOLY) X("dir", X_DIR) X("files", X_FILES) X("dirs", X_DIRS) X("(dir)", X_PDIR) X("(cd)", X_PCD) \
    X("dos", X_DOS) X("dos-status", X_DOSSTATUS) X("dos-message", X_DOSMESSAGE) X("screen-checksum", X_SCREENSUM) \
    X("mousepos", X_MOUSEPOS) X("clickpos", X_CLICKPOS) X("button?", X_BUTTONQ) \
    X("button", X_BUTTON) X("joystick", X_JOYSTICK) X("joystick?", X_JOYSTICKQ) \
    X("fillat", X_FILLAT) \
    X("tone", X_TONE) X("bgtone", X_BGTONE) X("quiet", X_QUIET) X("sound?", X_SOUNDQ) \
    X("note", X_NOTE) X("noteon", X_NOTEON) X("noteoff", X_NOTEOFF) X("voice?", X_VOICEQ) \
    X("voice-level", X_VOICELEVEL) X("midi", X_MIDI) X("setwave", X_SETWAVE) \
    X("setpulse", X_SETPULSE) X("setvolume", X_SETVOLUME) X("setpan", X_SETPAN) \
    X("setenvelope", X_SETENVELOPE) X("sound-checksum", X_SOUNDSUM) \
    X("play", X_PLAY) X("bgplay", X_BGPLAY) X("instrument", X_INSTRUMENT) \
    X("setinstrument", X_SETINSTRUMENT) X("setpatch", X_SETPATCH) \
    X("setwobble", X_SETWOBBLE) X("setvibrato", X_SETVIBRATO) X("settremolo", X_SETTREMOLO) \
    X("(edit-open)", X_EDITOPEN) X("(edit-run)", X_EDITRUN) X("(edit-done?)", X_EDITDONEQ) \
    X("edit-save", X_EDITSAVE) X("edit-done", X_EDITDONE) X("edit-file", X_EDITFILE) \
    X("edit-rename", X_EDITRENAME) X("edit-message", X_EDITMESSAGE) X("edit-line", X_EDITLINE) \
    X("(edit-help)", X_EDITHELP) X("(edit-nouse)", X_EDITNOUSE) X("(edit-ask)", X_EDITASK) \
    X("(edit-back)", X_EDITBACK) X("edit-word", X_EDITWORD) X("more", X_MORE) \
    X("pattern", X_PATTERN) X("track:", X_TRACK) X("end-pattern", X_ENDPATTERN) \
    X("kit", X_KIT) X("drum", X_DRUM) X("setdrum", X_SETDRUM) X("playsong", X_PLAYSONG) \
    X("loopsong", X_LOOPSONG) X("stopsong", X_STOPSONG) X("song?", X_SONGQ) \
    X("settempo", X_SETTEMPO) X("mute", X_MUTE) X("unmute", X_UNMUTE) \
    X("nextpattern", X_NEXTPATTERN) X("currentpattern", X_CURRENTPATTERN) \
    X("beatnumber", X_BEATNUMBER) X("fade", X_FADE) X("erasepattern", X_ERASEPATTERN) \
    X("erasepatterns", X_ERASEPATTERNS) \
    X("forward", X_FORWARD) X("fd", X_FORWARD) X("back", X_BACK) X("bk", X_BACK) \
    X("right", X_RIGHT) X("rt", X_RIGHT) X("left", X_LEFT) X("lt", X_LEFT) \
    X("home", X_HOME) X("setxy", X_SETXY) X("setx", X_SETX) X("sety", X_SETY) \
    X("setheading", X_SETHEADING) X("seth", X_SETHEADING) X("xcor", X_XCOR) X("ycor", X_YCOR) \
    X("pos", X_POS) X("heading", X_HEADING) X("penup", X_PENUP) X("pu", X_PENUP) \
    X("pendown", X_PENDOWN) X("pd", X_PENDOWN) X("pendown?", X_PENDOWNQ) \
    X("setpencolor", X_SETPENCOLOR) X("setpc", X_SETPENCOLOR) X("pencolor", X_PENCOLOR) \
    X("penpaint", X_PENPAINT) X("penerase", X_PENERASE) X("penreverse", X_PENREVERSE) \
    X("showturtle", X_SHOWTURTLE) X("st", X_SHOWTURTLE) X("hideturtle", X_HIDETURTLE) \
    X("ht", X_HIDETURTLE) X("shown?", X_SHOWNQ) X("clearscreen", X_CLEARSCREEN) \
    X("cs", X_CLEARSCREEN) X("wrap", X_WRAP) X("window", X_WINDOW) X("fence", X_FENCE) \
    X("towards", X_TOWARDS) X("distance", X_DISTANCE) X("flood", X_FILL) /* not FILL: Core's */ \
    X("setshape", X_SETSHAPE) X("setsh", X_SETSHAPE) X("shape", X_SHAPE) X("putsh", X_PUTSH) \
    X("getsh", X_GETSH) X("label", X_LABEL) X("filled", X_FILLED) X("tell", X_TELL) \
    X("who", X_WHO) X("setspeed", X_SETSPEED) X("setvelocity", X_SETVELOCITY) \
    X("speed", X_SPEED) X("velocity", X_VELOCITY) X("settrail", X_SETTRAIL) \
    X("sprite-load", X_SPRLOAD) X("sprite-reset", X_SPRRESET) X("sprite", X_SPRITE) \
    X("sprite-image", X_SPRIMAGE) X("sprite-bpp", X_SPRBPP) X("sprite-size", X_SPRSIZE) \
    X("sprite-at", X_SPRAT) X("sprite-pos", X_SPRPOS) X("sprite-show", X_SPRSHOW) \
    X("sprite-hide", X_SPRHIDE) X("sprite-depth", X_SPRDEPTH) X("sprite-flip", X_SPRFLIP) \
    X("sprite-palette", X_SPRPALETTE) X("sprite-mask", X_SPRMASK) X("sprite-hits", X_SPRHITS) \
    X("sprite-overlap?", X_SPROVERLAPQ) X("sprite-hit", X_SPRHIT) \
    X("sprite-velocity", X_SPRVELOCITY) X("sprite-velocity@", X_SPRVELOCITYF) \
    X("sprite-wrap", X_SPRWRAP) X("sprite-window", X_SPRWINDOW) X("sprite-fence", X_SPRFENCE) \
    X("sprite-bounce", X_SPRBOUNCE) X("sprite-stopped?", X_SPRSTOPPEDQ) \
    X("sprite-bounced?", X_SPRBOUNCEDQ)
#define XW_NAME(n, id) n "\0"
#define XW_ID(n, id) id,
#define XW_COUNT(n, id) +1
/* ---- the program's part (phase 4, 2026-12-29): what Forth's core needs
   from the program around it (FORTH.PRG's: fmain.c, fx16.s, fcon.c,
   sys6.c, tmotion.c; X16 Logo has its own):
     f_putc (forth.h)        a character printed
     forth_read_line         the next line typed into tib (fsys.h, above)
     fast_mem, FAST_SIZE     the fast area (FAST)
     f_x16, forth_x16_word   an X16 word, by its number: from compiled
                             code (lda #id / jsr f_x16; the caller's bank
                             and X kept) and from the interpreter
     x16_names, x16_ids,     the X16 words' table, in bank
     x16_count               X16_TABLE_BANK: their names (each NUL-ended,
                             the constants' after the words'), the words'
                             numbers, and how many words and constants
     forth_preludes          Forth source to compile at start-up, after
                             the core's own: a bank and an address each
     forth_trail_any,        while a word waits (MS, KEY), something to
     forth_trails            do now and then: FORTH.PRG draws the moving
                             turtles' trails
     con_readline            x16-kit/console's line editor, for ACCEPT
     f_namebuf, fname_keep,  file names (above, with the files)
     fname_get, fname_prefix
   Linking the core with only these (and a main) is how to check the
   list: anything else undefined is a new dependency. */
extern const char x16_names[];
extern const uint8_t x16_ids[];
extern const uint8_t x16_count[2];
#ifndef X16_TABLE_BANK
#define X16_TABLE_BANK SYS6_BANK /* FORTH.PRG's (sys6.c); X16 Logo gives its own */
#endif
void forth_x16_word(uint8_t id);
struct forth_prelude {
    uint8_t bank;
    const char *text;
};
extern const struct forth_prelude forth_preludes[];
extern const uint8_t forth_npreludes;
/* the X16's constants, their names in bank 6 after the words' (sys6.c
   x16_names), made at start-up with them: JOYSTICK's bits (x16-kit/input's JOY_*), Forth-style
   names, in bit order: each is 1 << its place in the list (sys2.c) */
#define X16CONSTS(X) \
    X("joy-right") X("joy-left") X("joy-down") X("joy-up") X("joy-start") X("joy-select") \
    X("joy-y") X("joy-b") X("joy-r") X("joy-l") X("joy-x") X("joy-a")
#define XC_NAME(n) n "\0"
#define XC_COUNT(n) +1
enum {
    X_LORES, X_HIRES, X_SETRES, X_RES, X_CLEAN, X_SETPIXEL, X_PIXEL,
    X_LINE, X_SETPALETTE, X_PALETTE, X_SETHIRESCOLORS, X_SETDITHER,
    X_TEXTSCREEN, X_SCREENSUM, X_MOUSEPOS, X_CLICKPOS, X_BUTTONQ, X_BUTTON,
    X_JOYSTICK, X_JOYSTICKQ, X_FILLAT, X_SPLITSCREEN, X_FULLSCREEN,
    X_SETXOR, X_FILLRECT, X_LABELAT, X_FILLPOLY,
    /* from X_DIR: the file system's (dos17.c, bank 17) */
    X_DIR, X_FILES, X_DIRS, X_PDIR, X_PCD, X_DOS, X_DOSSTATUS, X_DOSMESSAGE,
    X6_END_
};
#define X8_FIRST 64
enum {
    X_TONE = X8_FIRST, X_BGTONE, X_QUIET, X_SOUNDQ, X_NOTE, X_NOTEON, X_NOTEOFF,
    X_VOICEQ, X_VOICELEVEL, X_MIDI, X_SETWAVE, X_SETPULSE, X_SETVOLUME,
    X_SETPAN, X_SETENVELOPE, X_SOUNDSUM, X_PLAY, X_BGPLAY, X_INSTRUMENT,
    X_SETINSTRUMENT, X_SETPATCH, X_SETWOBBLE, X_SETVIBRATO, X_SETTREMOLO,
    /* EDIT's (edit18.c, in bank 18): from here on */
    X_EDITOPEN, X_EDITRUN, X_EDITDONEQ, X_EDITSAVE, X_EDITDONE, X_EDITFILE, X_EDITRENAME,
    X_EDITMESSAGE, X_EDITLINE, X_EDITHELP, X_EDITNOUSE, X_EDITASK,
    X_EDITBACK, X_EDITWORD, X_MORE, /* MORE: bank 18 for room (edit18.c) */
    X8_END_
};
#define X9_FIRST 128
enum {
    X_PATTERN = X9_FIRST, X_TRACK, X_ENDPATTERN, X_KIT, X_DRUM, X_SETDRUM,
    X_PLAYSONG, X_LOOPSONG, X_STOPSONG, X_SONGQ, X_SETTEMPO, X_MUTE, X_UNMUTE,
    X_NEXTPATTERN, X_CURRENTPATTERN, X_BEATNUMBER, X_FADE, X_ERASEPATTERN,
    X_ERASEPATTERNS,
    X9_END_
};
/* bank 16's: the sprites (sys16.c), x16-kit/sprite */
#define XS_FIRST 160
enum {
    X_SPRLOAD = XS_FIRST, X_SPRRESET, X_SPRITE, X_SPRIMAGE, X_SPRBPP, X_SPRSIZE, X_SPRAT,
    X_SPRPOS, X_SPRSHOW, X_SPRHIDE, X_SPRDEPTH, X_SPRFLIP, X_SPRPALETTE, X_SPRMASK,
    X_SPRHITS, X_SPROVERLAPQ, X_SPRHIT, X_SPRVELOCITY, X_SPRVELOCITYF,
    /* the edge modes in x16-kit/sprite's order: WRAP, WINDOW (its LIMIT),
       FENCE (STOP), BOUNCE */
    X_SPRWRAP, X_SPRWINDOW, X_SPRFENCE, X_SPRBOUNCE, X_SPRSTOPPEDQ, X_SPRBOUNCEDQ,
    XS_END_
};
#define X11_FIRST 192
enum {
    X_FORWARD = X11_FIRST, X_BACK, X_RIGHT, X_LEFT, X_HOME, X_SETXY, X_SETX, X_SETY,
    X_SETHEADING, X_XCOR, X_YCOR, X_POS, X_HEADING, X_PENUP, X_PENDOWN, X_PENDOWNQ,
    X_SETPENCOLOR, X_PENCOLOR, X_PENPAINT, X_PENERASE, X_PENREVERSE, X_SHOWTURTLE,
    X_HIDETURTLE, X_SHOWNQ, X_CLEARSCREEN, X_WRAP, X_WINDOW, X_FENCE, X_TOWARDS, X_DISTANCE,
    X_FILL, X_SETSHAPE, X_SHAPE, X_PUTSH, X_GETSH, /* from X_LABEL: bank 13's (turtle13.c, with DISTANCE), from X_SETSPEED
       bank 16's (tmotion.c): bank 11 had no room */
    X_LABEL, X_FILLED, X_TELL, X_WHO, X_SETSPEED, X_SETVELOCITY, X_SPEED, X_VELOCITY, X_SETTRAIL,
    X11_END_
};
/* Logo with Forth's own (lforth31.c, bank 31; trial 2026-12-31, branch
   try-forth-arrays): Logo's arrays reached from Forth. FORTH.PRG has
   no names for them. */
#define XL_FIRST 240
enum {
    X_ITEMSN = XL_FIRST, /* ITEMS; then each @ and its !, by depth (lforth31.c
                            works out which from the number: no table) */
    X_ITEMF, X_ITEMS_, X_2ITEMF, X_2ITEMS, X_3ITEMF, X_3ITEMS,
    X_TOCELLS, X_TOITEMS, /* ITEMS>CELLS CELLS>ITEMS: a whole array at once */
    XL_END_
};
_Static_assert(X11_END_ <= XL_FIRST, "bank 11's X16 words overlap Logo's");
_Static_assert(X6_END_ <= X8_FIRST, "bank 6's X16 words overlap bank 8's");
_Static_assert(X8_END_ <= X9_FIRST, "bank 8's X16 words overlap bank 9's");
_Static_assert(X9_END_ <= XS_FIRST, "bank 9's X16 words overlap bank 16's");
_Static_assert(XS_END_ <= X11_FIRST, "bank 16's X16 words overlap bank 11's");
_Static_assert(X11_END_ <= 256, "bank 11's X16 words run past 255");

#endif
