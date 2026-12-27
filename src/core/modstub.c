/* modstub.c — the module primitives' table entries (core/module.h).
 * Code bank BANK_MODSTUB (15): the table's 4-bit bank field can't name
 * BANK_MODULES (24), where their code is (module.c), so each goes there
 * through far.c module_op. A left-out module's primitives are pointed
 * at p_notloaded.
 */
#if defined(HAL_X16)
#pragma clang section text = ".bank15.text" rodata = ".bank15.rodata"
#endif

#include "core/module.h"
#include "prims/prims.h"

obj p_notloaded(void) { return module_op(MOP_NOTLOADED); }
obj p_loadmodule(void) { return module_op(MOP_LOAD); }
obj p_unloadmodule(void) { return module_op(MOP_UNLOAD); }
obj p_modules(void) { return module_op(MOP_MODULES); }
