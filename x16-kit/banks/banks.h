/* banks.h — running C code from banked RAM on the Commander X16, with
   llvm-mos. Part of x16-kit (MIT licence; see README.md).

   The X16 maps one 8 KB bank of its banked RAM (up to 256 of them) at
   $A000-$BFFF; the RAM bank register at $00 chooses which. Code can
   run there, so a program can keep most of its code in banks and only
   a little in the 38 KB of resident RAM ($0801-$9EFF). A linker script
   gives each bank a section, .bankN; the build cuts the banks out of
   the linked program into one file (pack_banks.py), and the program
   loads it at start-up (bankload.h).

   The rules that make this work (check_banks.py checks 1, 2, 3 and 4
   on the linked program):
    1. Banked code may call any resident function directly.
    2. Resident code calls into a bank only through a FAR wrapper: a
       resident function that maps the bank in, calls, and maps the
       caller's bank back (FAR and FARV below). The wrappers are the
       only resident functions allowed to call into $A000-$BFFF.
    3. Code in one bank never calls code in another bank directly: it
       calls a resident FAR wrapper.
    4. Banked code never writes the bank register itself: that would
       unmap the code that is running. It also only reads and writes
       data in $A000-$BFFF that belongs to its own bank.
    5. A resident function that maps a bank to reach data puts the
       previous bank back before it returns, so the banked caller's
       code is mapped in again.
    6. A function pointer given to resident code that may switch banks
       must point to resident code, since the callee's bank, not the
       caller's, is mapped when it is called. The checker can't see
       these calls.

   A banked source file starts with

     #pragma clang section text = ".bank3.text" rodata = ".bank3.rodata"

   so its functions and named constants go to bank 3; its variables
   stay in resident RAM (or add data = ".bank3.data", and the linker
   script must place .bank3.data). String literals stay resident
   whatever the pragma says: wrap them in BSTR to move them.

   Settings, defined before the #include:
     BANK_GET()     the bank register's value (default: read $00)
     BANK_SET(b)    set it (default: write $00)
   for a program that changes banks through functions of its own.

   Compiled for anything but the 6502 (a native build of the same
   program, for testing), FAR and FARV just make the call and BSTR is
   the plain string. */
#ifndef X16KIT_BANKS_H
#define X16KIT_BANKS_H

#include <stdint.h>

#ifndef BANK_GET
#define BANK_GET() (*(volatile uint8_t *)0x00)
#endif
#ifndef BANK_SET
#define BANK_SET(b) (*(volatile uint8_t *)0x00 = (b))
#endif

/* FAR(bank, expr): run expr, a call into `bank`, with that bank mapped,
   then map the caller's bank back; its value is expr's. FARV(bank,
   stmt) does the same for a call with no value. Use them only inside
   a resident wrapper function marked FAR_WRAPPER, one per banked
   entry point, and mark the entry point BANKED_ENTRY. */
#if defined(__mos__)
#define FAR(bank, expr)                                                       \
    ({                                                                        \
        uint8_t far_saved_ = BANK_GET();                                      \
        BANK_SET(bank);                                                       \
        __auto_type far_result_ = (expr);                                     \
        BANK_SET(far_saved_);                                                 \
        far_result_;                                                          \
    })
#define FARV(bank, stmt)                                                      \
    do {                                                                      \
        uint8_t far_saved_ = BANK_GET();                                      \
        BANK_SET(bank);                                                       \
        stmt;                                                                 \
        BANK_SET(far_saved_);                                                 \
    } while (0)
#else
#define FAR(bank, expr) (expr)
#define FARV(bank, stmt) stmt
#endif

/* Neither may be inlined: link-time optimisation would otherwise copy
   a banked function into its resident wrapper, or a wrapper's direct
   call into a bank into the wrapper's resident caller, breaking rule 2
   (the checker then fails). */
#define BANKED_ENTRY __attribute__((noinline))
#define FAR_WRAPPER __attribute__((noinline))

/* FAR_STUB(type, name, (params), (args), bank, target): a resident
   entry point `type name(params)` into `target`, a function of `bank`
   with the very same parameters and result, as a 6-byte stub that
   calls far_tramp (far_tramp.s, which the program links). A FAR
   wrapper in C takes about 22 resident bytes; a stub costs about 60
   cycles more a call. FARV_STUB(name, (params), (args), bank, target)
   is the same for a function with no result. args are params' names,
   in order: the stub hands the caller's registers on unchanged, so it
   can't convert, reorder or add an argument (write a FAR wrapper for
   that). Both functions are declared here too, so a prototype
   elsewhere that differs is a compile error. check_banks.py checks
   that each stub's target is a function of its bank.
   On anything but the 6502 they are plain functions making the call. */
#if defined(__mos__)
/* naked: the body is the whole function, and the "i" operands make the
   target a real reference, so link-time optimisation keeps it */
#define FAR_STUB(type, name, params, args, bank, target)                      \
    type target params;                                                       \
    type name params;                                                         \
    _Pragma("clang diagnostic push")                                          \
    _Pragma("clang diagnostic ignored \"-Wunused-parameter\"")                \
    __attribute__((naked)) type name params                                   \
    {                                                                         \
        __asm__ volatile("jsr far_tramp\n\t.byte %0\n\t.short %1-1"           \
                         :: "i"(bank), "i"(target));                          \
    }                                                                         \
    _Pragma("clang diagnostic pop")
#define FARV_STUB(name, params, args, bank, target)                           \
    FAR_STUB(void, name, params, args, bank, target)
#else
#define FAR_STUB(type, name, params, args, bank, target)                      \
    type target params;                                                       \
    type name params { return target args; }
#define FARV_STUB(name, params, args, bank, target)                           \
    void target params;                                                       \
    void name params { target args; }
#endif

/* BSTR("text"): a string constant in the calling file's bank, not in
   resident RAM. Only for strings read while that bank is mapped (by
   code in the same bank, or passed straight to a resident function
   that reads them before returning), never kept and read later from
   another bank. */
#if defined(__mos__)
#define BSTR(s) ({ static const char bstr_[] = s; (const char *)bstr_; })
#else
#define BSTR(s) (s)
#endif

#endif
