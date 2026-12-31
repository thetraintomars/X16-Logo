/*
 * closing.c — CLOSEALL, DRIBBLE and NODRIBBLE, which report a file that
 * couldn't be written (core/writeerr.c), and ROOM. Code bank BANK_TURTLES (14):
 * from streams.c (bank 10), which was full; a bank of 15 or below, so
 * the primitive table can name it (no resident wrapper).
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank14.text" rodata = ".bank14.rodata"
#endif

#include "core/bank.h"
#include "core/error.h"
#include "core/heap.h"
#include "core/number.h"
#include "hal/hal.h"
#include "prims/prims.h"

/* CLOSEALL: all of them first, then one that failed (the name needs no
   protecting: closing allocates nothing); as streams.c close_stream */
obj p_closeall(void)
{
    uint8_t bad = 0;
    obj bad_name = NIL;
    for (int8_t h = HAL_FILES; h--;) {
        obj name = stream_name[h];
        if (name == NIL)
            continue;
        if (h == stream_reader)
            stream_reader = -1;
        if (h == con_output)
            con_output = -1;
        stream_name[h] = NIL;
        stream_path[h] = NIL;
        uint8_t r = hal_fclose(h);
        if (r)
            bad = r, bad_name = name;
    }
    write_report(bad, bad_name);
    return NOVALUE;
}

/* DRIBBLE "name: a transcript of the screen and the typing; not a
   stream (CLOSE and CLOSEALL leave it), as in UCBLogo */
obj p_dribble(void)
{
    if (con_dribble >= 0)
        err_simple(17, BSTR("Already dribbling"));
    char *text = file_name_arg(0);
    int8_t h = hal_fopen(text, 'w');
    if (h < 0)
        err_cant_open(text);
    con_dribble = h;
    return NOVALUE;
}

obj p_nodribble(void)
{
    int8_t h = con_dribble;
    con_dribble = -1;
    write_report(hal_fclose(h), NIL);   /* -1: nothing; NIL: "the DRIBBLE file" */
    return NOVALUE;
}

/* ROOM: the KB that can still be written to the card, after the margin
   Logo keeps free (hal.h hal_room); no limit (x16emu's host folder):
   the largest integer */
obj p_room(void)
{
    hal_room_for(0);
    uint32_t kb = hal_room_kb;
    return num_from_i32(kb > 0x7FFFFFFFul ? 0x7FFFFFFF : (int32_t)kb);
}
