/*
 * evalslow.c — the evaluator's rarely taken paths, kept out of resident
 * RAM: code bank BANK_EVALSLOW (19, shared with CASCADE), through
 * far.c wrappers.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank19.text" rodata = ".bank19.rodata"
#endif

#include "core/bank.h"
#include "core/number.h"
#include "core/obj.h"

/* REPEAT's next round number after i, or NIL when count rounds are done
   (count -1: FOREVER), for rounds or counts that are not small whole
   numbers (eval.c repeat_next takes those). */
BANKED_ENTRY obj repeat_next_slow_impl(obj oi, obj oc)
{
    num n;
    int32_t i, count;
    num_of(oi, &n);
    num_to_int(&n, &i);
    num_of(oc, &n);
    num_to_int(&n, &count);
    i = (int32_t)((uint32_t)i + 1);   /* FOREVER may run past 2^31 */
    return i > count && count >= 0 ? NIL : num_from_i32(i);
}
