/*
 * streams.c — files as Logo streams, as in UCBLogo:
 *
 *   OPENREAD OPENWRITE OPENAPPEND "name   open a file (not yet in use)
 *   SETREAD "name / SETREAD []          READLIST READWORD READCHAR(S)
 *                                       and KEYP read the file / the
 *                                       keyboard again
 *   SETWRITE "name / SETWRITE []        PRINT TYPE SHOW PO ... write to
 *                                       the file / the screen again
 *   READER WRITER                       the file in use, or []
 *   ALLOPEN                             the open files, newest first
 *   EOFP (EOF?)                         nothing left to read (false
 *                                       for the keyboard)
 *   OPENUPDATE "name                    open to read and write; made if
 *                                       it isn't there; starts at its end
 *   READPOS WRITEPOS                    the reader's / writer's position
 *   SETREADPOS n, SETWRITEPOS n         (bytes from 0); an update file
 *                                       has one position for both
 *   CLOSE "name, CLOSEALL
 *   (CLOSEALL, DRIBBLE and NODRIBBLE: closing.c, bank 14)
 *
 * Files are named by the word they were opened with (case ignored).
 * The instructions typed at the prompt always come from the keyboard;
 * only the read primitives follow SETREAD. Error messages always go to
 * the screen.
 *
 * Code bank 10 (BANK_MATHS: moved there from the REPL's bank 7 when that
 * filled up; it only calls resident code). The handles are the HAL's
 * (hal.h hal_fopen), shared with LOAD, SAVE and the library, so at most
 * HAL_FILES files are open in all.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank10.text" rodata = ".bank10.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/printer.h"
#include "core/word.h"
#include "hal/hal.h"
#include "prims/prims.h"

/* the name of the stream on each HAL handle, NIL if the handle isn't a
   stream (a GC root: eval.c); the handle being read (-1: keyboard) */
obj stream_name[HAL_FILES];
/* the name each was opened with as the drive knows it (SETPREFIX's
   folder in front), a string, for the X16 HAL to open it again
   (hal.h file_path, core/fname.c; a GC root: eval.c) */
obj stream_path[HAL_FILES];
int8_t stream_reader = -1;
static uint16_t opened[HAL_FILES], nopened;  /* opening order, for ALLOPEN */

/* the open stream called name, or -1 */
static int8_t find(obj name)
{
    obj c = word_canon(name);
    for (int8_t h = 0; h < HAL_FILES; ++h)
        if (stream_name[h] != NIL && word_canon(stream_name[h]) == c)
            return h;
    return -1;
}

/* "File X already open" (41), "File X not open" (42), as UCBLogo */
static NORETURN void err_file(obj name, uint8_t code, const char *what)
{
    err_begin();
    err_code = code;
    err_str(BSTR("File "));
    err_obj(name);
    err_str(what);
    err_throw();
}

/* a stream's name: a word, or a number as a word (UCBLogo) */
static obj as_name(obj x)
{
    if (is_word(x))
        return x;
    if (!is_wordlike(x))
        err_bad_input(x);
    /* intern, not word_from_text: that makes "5" the number again */
    return intern(txt_a, obj_text(x, txt_a));
}

static obj stream_arg(void) { return as_name(pargs[0]); }

static int8_t open_stream(obj name)
{
    int8_t h = find(name);
    if (h < 0)
        err_file(name, 42, " not open");
    return h;
}

static obj open_file(char mode)
{
    obj name = stream_arg();
    if (find(name) >= 0)
        err_file(name, 41, " already open");
    char *text = file_name_arg(0);
    /* the path first: making it may collect garbage or run out of room,
       which mustn't leave a file open with no stream */
    obj path = name_string(text);
    int8_t h = hal_fopen(text, mode);
    if (h < 0)
        err_cant_open(text);
    stream_name[h] = name;
    stream_path[h] = path;
    opened[h] = ++nopened;
    return NOVALUE;
}

obj p_openread(void) { return open_file('r'); }

/* ERASEFILE "name: a missing file is an error ("File x isn't there", so
   a mistyped name is noticed), unless (ERASEFILE "name "quiet), which
   is UCBLogo's ERASEFILE. A file of the cartridge's library can't be
   erased, and says so (Tim, 2026-12-27): on the X16, a file that
   can't be erased from the card but opens to read is the cartridge's,
   as opening tries the card first. */
obj p_erasefile(void)
{
    bool quiet = quiet_arg(1);
    char *name = file_name_arg(0);
    if (hal_fdelete(name) || quiet)
        return NOVALUE;
    uint8_t why = FILE_MISSING;
#if defined(HAL_X16)
    int8_t h = hal_fopen(name, 'r');
    if (h >= 0) {
        hal_fclose(h);
        why = FILE_IN_CART;
    }
#endif
    write_report_text(why, name);
    return NOVALUE;
}
obj p_openwrite(void) { return open_file('w'); }

obj p_openappend(void) { return open_file('a'); }
obj p_openupdate(void) { return open_file('u'); }

/* READPOS ... : the file being read or written; an error for the
   keyboard or the screen, or a file whose position can't be known (the
   cartridge's library) */
static int8_t pos_file(int8_t h, bool reading)
{
    if (h < 0)
        err_simple(4, reading ? BSTR("Not reading from a file")
                              : BSTR("Not writing to a file"));
    return h;
}

static obj tell(int8_t h)
{
    uint32_t pos;
    if (!hal_ftell(h, &pos))
        err_simple(4, BSTR("Can't tell the file's position"));
    return num_from_i32((int32_t)pos);
}

static obj seek(int8_t h)
{
    int32_t pos = arg_int(0);
    if (pos < 0)
        err_bad_input(pargs[0]);
    if (!hal_fseek(h, (uint32_t)pos))
        err_simple(4, BSTR("Can't set the file's position"));
    return NOVALUE;
}

obj p_readpos(void) { return tell(pos_file(stream_reader, true)); }
obj p_writepos(void) { return tell(pos_file(con_output, false)); }
obj p_setreadpos(void) { return seek(pos_file(stream_reader, true)); }
obj p_setwritepos(void) { return seek(pos_file(con_output, false)); }

/* how writing it went (hal_fclose), for write_report; CLOSEALL
   (closing.c) does the same */
static uint8_t close_stream(int8_t h)
{
    if (h == stream_reader)
        stream_reader = -1;
    if (h == con_output)
        con_output = -1;
    stream_name[h] = NIL;
    stream_path[h] = NIL;
    return hal_fclose(h);
}

obj p_close(void)
{
    obj name = stream_arg();
    write_report(close_stream(open_stream(name)), name);
    return NOVALUE;
}

/* SETREAD / SETWRITE: a stream's name, or [] for the keyboard / screen */
static int8_t which(void)
{
    obj x = pargs[0];
    if (x == NIL)
        return -1;
    return open_stream(as_name(x));
}

obj p_setread(void)
{
    stream_reader = which();
    return NOVALUE;
}

obj p_setwrite(void)
{
    con_output = which();
    return NOVALUE;
}

static obj name_of(int8_t h) { return h < 0 ? NIL : stream_name[h]; }

obj p_reader(void) { return name_of(stream_reader); }
obj p_writer(void) { return name_of(con_output); }

/* the open streams, newest first (UCBLogo); handles are reused, so the
   order comes from `opened`, not from the handles */
obj p_allopen(void)
{
    lbuild lb;
    lb_init(&lb);
    PROTECT(lb.head);
    uint16_t below = 0xFFFF;   /* the last one listed */
    for (;;) {
        int8_t best = -1;
        for (int8_t h = 0; h < HAL_FILES; ++h)
            if (stream_name[h] != NIL && opened[h] < below &&
                (best < 0 || opened[h] > opened[best]))
                best = h;
        if (best < 0)
            break;
        lb_add(&lb, stream_name[best]);
        below = opened[best];
    }
    UNPROTECT(1);
    return lb.head;
}

/* the keyboard never ends (UCBLogo asks whether its standard input has) */
obj p_eofp(void) { return truth_obj(stream_reader >= 0 && hal_feof(stream_reader)); }

/* ---- READCHAR / READCHARS / KEYP --------------------------------------
   Characters from the input stream (con_getc): the keyboard, without
   echo and without waiting for Return, so games can read single keys
   (the arrow keys come as their codes: ASCII READCHAR is 145 for up). As
   in UCBLogo, reading from a file reads its characters in order, so the
   rest of a line is then read as instructions; at the end of input
   READCHAR outputs []. (From repl.c, 2026-12-26: bank 7 was full.) */
static int read_input_char(void)
{
    return stream_reader >= 0 ? hal_fgetc(stream_reader) : con_getc();
}

obj p_readchar(void)
{
    int c = read_input_char();
    if (c < 0)
        return NIL;
    char ch = (char)c;
    return intern(&ch, 1);
}

/* READCHARS n: n characters as one word ([] if none are left) */
obj p_readchars(void)
{
    int32_t n = arg_int(0);
    if (n > WORD_MAX)   /* a word's most: an error, not fewer silently */
        err_bad_input(pargs[0]);
    uint8_t k = 0;
    while (k < n) {
        int c = read_input_char();
        if (c < 0)
            break;
        txt_a[k++] = (char)c;
    }
    return k ? intern(txt_a, k) : NIL;
}

obj p_keyp(void)
{
    return truth_obj(stream_reader >= 0 ? !hal_feof(stream_reader) : con_keyp());
}
