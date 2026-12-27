/* redef.c — may a program redefine a primitive? (TO, DEFINE, COPYDEF,
   ERASE: prims/listing.c). Code bank 9 (BANK_REDEF), through far.c's
   fixed_primitive: bank 12 had no room for REDEFP (in bank 20 until
   2026-12-27, which then had 14 bytes free). */
#if defined(HAL_X16)
#pragma clang section text = ".bank9.text" rodata = ".bank9.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/evalint.h"
#include "core/heap.h"
#include "core/stack.h"
#include "core/word.h"
#include "prims/prims.h"

/* Primitives here that are library procedures in UCBLogo (or not in it
   at all): a program may define its own, as it could in UCBLogo (many
   from the books define QUOTED, REVERSE, ABS, ...). */
static const char redefinable_names[] =
    " abs do.until do.while for foreach gensym ignore invoke localmake mdarray"
    " mditem mdsetitem name quoted recycle reverse until while xcor ycor ";

static bool redefinable(const char *name)
{
    for (const char *p = redefinable_names; *p; ++p) {
        if (*p != ' ')
            continue;
        const char *a = p + 1, *b = name;
        while (*b && *a == *b)
            ++a, ++b;
        if (!*b && *a == ' ')
            return true;
    }
    return false;
}

/* bind (name's binding) holds a primitive a program may not replace? */
BANKED_ENTRY bool fixed_primitive_impl(obj bind)
{
    obj p = bind == NIL ? NIL : node_b(bind);
    if (!IS_FIX(p) || redefinable(prim_name((uint16_t)fixval(p))))
        return false;
    /* REDEFP "TRUE (UCBLogo): any primitive may be redefined */
    obj r = word_find_bind(intern_cstr(BSTR("redefp")));
    return r == NIL || !is_word(node_a(r)) || word_canon(node_a(r)) != w_true;
}
