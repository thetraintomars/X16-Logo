/* modstub.c — table entries for primitives whose code is in a bank the
 * table's 4-bit bank field can't name. Code bank BANK_MODSTUB (15).
 * The module primitives (core/module.h) go to BANK_MODULES (24, module.c)
 * through far.c module_op; a left-out module's primitives are pointed at
 * p_notloaded. SETPREFIX and PREFIX go to BANK_PREFIX (20, prefix.c)
 * through far.c prefix_op.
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
obj p_setprefix(void) { return prefix_op(0); }
obj p_prefix(void) { return prefix_op(1); }
