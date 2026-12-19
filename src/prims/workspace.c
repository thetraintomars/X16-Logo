/* workspace.c — BURY UNBURY BURIEDP. Runs from code bank BANK_DATA2 (6;
   moved from bank 8, BANK_LOOPS, when FOR needed its room).
   A buried procedure works as usual but is left out of listings and
   ERALL (Step 7); library procedures are buried when loaded. The flag
   is WF_BURIED on the name's canonical word. */
#if defined(HAL_X16)
#pragma clang section text = ".bank6.text" rodata = ".bank6.rodata"
#endif

#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "core/word.h"
#include "prims/prims.h"

static void set_buried(obj w, bool on)
{
    if (!is_word(w))
        err_bad_input(w);
    obj c = word_canon(w);
    uint8_t f = node_extra(c);
    node_set_extra(c, (uint8_t)(on ? f | WF_BURIED : f & ~WF_BURIED));
}

static void bury_list(obj x, bool on)
{
    for (; x != NIL; x = cdr(x))
        set_buried(car(x), on);
}

/* a name, a list of names, or a contents list [procs names plists]
   (BURY CONTENTS, UNBURY BURIED): the flag is the name's, so it covers
   a procedure, variable and property list of that name together */
static obj bury(bool on)
{
    obj x = pargs[0];
    if (!is_list(x)) {
        set_buried(x, on);
    } else if (x != NIL && is_list(car(x))) {
        for (; x != NIL; x = cdr(x)) {
            if (!is_list(car(x)))
                err_bad_input(car(x));
            bury_list(car(x), on);
        }
    } else {
        bury_list(x, on);
    }
    return NOVALUE;
}

obj p_bury(void) { return bury(true); }
obj p_unbury(void) { return bury(false); }

obj p_buriedp(void)
{
    if (num_is_number_obj(pargs[0]))   /* a number is a word, never buried */
        return w_false;
    if (!is_word(pargs[0]))
        err_bad_input(pargs[0]);
    return truth_obj((node_extra(word_canon(pargs[0])) & WF_BURIED) != 0);
}
