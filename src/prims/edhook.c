/*
 * edhook.c — the editor's round trip to Logo (F1, F7, F8, F9). Code bank
 * BANK_SOUND (11).
 *
 * When F1, F7, F8 or F9 leaves the editor, .EDIT outputs the key's
 * number. EDIT (lib/LOGOLIB/LIB.EDLOOP.LG) then takes the text with
 * .EDTEXT, runs the Logo procedure EDIT.Fn on it, puts the result back
 * with .EDLINES and calls .EDIT [] again, which opens the editor on that
 * text with the cursor on the same line. So help, formatting and loading
 * are library procedures that users may replace.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank11.text" rodata = ".bank11.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/memmap.h"
#include "core/number.h"
#include "core/stack.h"
#include "core/word.h"
#include "prims/prims.h"
#include "services/edbuf.h"
#include "services/editor.h"


uint8_t ed_keep;   /* .EDLINES filled the text: 1, or 2 with a message */

/* .EDTEXT: [line [text lines] column], the cursor's line, the text as a
   list of words, one per line (kept as typed: digits stay text), and the
   cursor's column (from 0). A line too long for a word (WORD_MAX) can't
   go to Logo whole: then [], the text is left as it is, and .EDIT []
   opens it again saying which line (LIB.EDLOOP.LG). */
obj p_edtext(void)
{
    lbuild b;
    lb_init(&b);
    PROTECT(b.head);
    edit_rewind();
    int n;
    uint16_t line = 0;
    while ((n = edit_readline(txt_a, WORD_MAX + 1)) >= 0) {
        ++line;
        if (n & ED_LONG) {
            err_begin();
            err_str(BSTR(" Line "));
            err_obj(mkfix(line));
            err_str(BSTR(" is too long for this key (255 characters at most)"));
            ed_keep = 2;   /* .EDIT []: the text as it is, and this */
            UNPROTECT(1);
            return NIL;
        }
        lb_add(&b, intern(txt_a, (uint8_t)n));   /* as READWORD makes words */
    }
    obj out = cons(num_from_i32(edit_cur_col()), NIL);
    PROTECT(out);
    out = cons(b.head, out);
    out = cons(num_from_i32(edit_cur_line()), out);
    UNPROTECT(2);
    return out;
}

/* (.EDLINES lines line [message]): the text the editor opens next, with
   the cursor on that line (and the message on the status line) */
obj p_edlines(void)
{
    obj l = arg_list(0);
    int32_t at = arg_int(1);
    if (sp >= (uint16_t)(STACK_BANKS - ED_BANKS) * 4096u)
        err_simple(2, BSTR("Not enough room to edit here"));
    edbuf_open();
    for (; l != NIL; l = cdr(l))
        edit_put_line(txt_a, word_text(car(l), txt_a));
    edit_start();
    edit_goto_line(at < 1 ? 1 : at > 65535 ? 65535 : (uint16_t)at);
    ed_keep = 1;
    if (pargc > 2) {   /* a message: kept in err_msg until .EDIT shows it */
        uint8_t n = word_text(pargs[2], txt_a), i = 0;
        err_msg[0] = ' ';
        for (; i < n && i < 118; ++i)   /* err_msg holds 120 (error.c ERR_MAX) */
            err_msg[i + 1] = txt_a[i];
        err_msg[i + 1] = 0;
        ed_keep = 2;
    }
    return NOVALUE;
}
