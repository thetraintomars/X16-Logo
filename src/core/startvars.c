/*
 * startvars.c — the variables Logo sets at start-up (LOGOVERSION,
 * LOGOPLATFORM, CASEIGNOREDP), buried as UCBLogo has them. LOGOPLATFORM
 * is "X16 (the host build too, which stands in for the X16), so a
 * program can tell this Logo from UCBLogo, which sets it to the system
 * it runs on ("Darwin, "Windows ...). Called once from the REPL
 * (repl.c) through start_vars (far.c).
 *
 * Code bank 21 (BANK_FILES2): bank 7 had no room (2026-12-20).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank21.text" rodata = ".bank21.rodata"
#endif

#include "core/bank.h"
#include "core/heap.h"
#include "core/word.h"

static void special_var(const char *name, obj v)
{
    PROTECT(v);
    obj w = word_canon(intern_cstr(name));
    PROTECT(w);
    node_set_a(word_bind(w), v);
    node_set_extra(w, node_extra(w) | WF_BURIED);
    UNPROTECT(2);
}

BANKED_ENTRY void start_vars_impl(void)
{
    special_var(BSTR("logoversion"), word_from_text(BSTR("0.3"), 3));
    special_var(BSTR("logoplatform"), word_from_text(BSTR("X16"), 3));
    special_var(BSTR("caseignoredp"), w_true);
}
