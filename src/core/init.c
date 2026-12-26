/* init.c — interpreter startup and shutdown flag (resident). */
#include "core/bank.h"
#include "core/eval.h"
#include "core/heap.h"
#include "core/memmap.h"
#include "core/module.h"
#include "core/repl.h"
#include "core/stack.h"
#include "core/word.h"
#include "prims/prims.h"

void logo_setup(void);    /* far.c */

bool logo_quit;

void repl_quit(void) { logo_quit = true; }

int8_t logo_init(void)
{
    uint16_t banks = mem_bank_count();
    if (banks < MIN_BANKS)
        return LOGO_INIT_NO_MEMORY;
    if (!hal_load_code(CODE_BANK0, CODE_BANKS))
        return LOGO_INIT_NO_CODE;
    uint16_t heap_banks = banks - HEAP_BANK0;
    if (heap_banks > HEAP_BANKS_MAX)
        heap_banks = HEAP_BANKS_MAX;
    heap_init(HEAP_BANK0, (uint8_t)heap_banks);
    stack_init(STACK_BANK0);
    mod_out = 0;    /* every module (golden RAM: whatever ran before left it) */
    logo_setup();   /* the rest, from a code bank (setup.c) */
    return LOGO_INIT_OK;
}
