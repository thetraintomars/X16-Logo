/* module.h — modules: parts of Logo that can be left out (phase C,
 * 2026-12-26), so their code banks can hold workspace or new features.
 *
 *   sound   NOTE, the voices, songs and drums (code banks 22-23; the
 *           drum kit's names in 24 stay, with module.c)
 *   games   turtles that move by themselves, tiles (bank 16)
 *   hires   the 640x480 mode (bank 25)
 *
 * Everything is loaded unless LOGO.CFG, beside LOGO.PRG, says otherwise:
 *
 *   ; a comment
 *   leave sound games
 *
 * A module left out costs nothing per call: its primitives' table
 * entries point at a "not loaded" primitive instead (module.c, bank 15),
 * and the core's few calls into its banks check mod_out first. Its
 * banks go to the heap (heap_add_bank) while there is room for them.
 */
#ifndef MODULE_H
#define MODULE_H

#include <stdint.h>

#include "core/error.h"
#include "core/obj.h"

enum { MOD_SOUND = 1, MOD_GAMES = 2, MOD_HIRES = 4 };

/* the modules left out (MOD_* bits). X16: in golden RAM, so the 60 Hz
   dispatcher (x16/vsync.s) can test it with any bank mapped
   (memmap.h). Zeroed by logo_init before anything else runs. */
#if defined(HAL_X16)
#define mod_out (*(volatile uint8_t *)0x045B)
#else
extern uint8_t mod_out;
#endif

/* the module primitives' entries (core/modstub.c, bank BANK_MODSTUB):
   LOADMODULE, UNLOADMODULE, MODULES, and the one a left-out module's
   primitives are pointed at */
obj p_notloaded(void);
enum { MOP_NOTLOADED, MOP_LOAD, MOP_UNLOAD, MOP_MODULES };
obj module_op(uint8_t op);         /* resident (far.c): into BANK_MODULES */
obj module_dispatch(uint8_t op);   /* module.c */

/* start-up (main.c, through far.c): read LOGO.CFG, leave out what it
   names */
void module_setup(void);
/* the error a left-out module's primitive gives: "<prim> needs the
   <name> module, which isn't loaded" (far.c, NORETURN) */
NORETURN void module_missing(uint8_t mod);

#endif
