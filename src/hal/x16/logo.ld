/* logo.ld — X16 Logo linker script.
 *
 * Same as llvm-mos's cx16 link.ld (a PRG loaded at $0801 with a BASIC
 * SYS stub), plus banked code: sections .bankN.text / .bankN.rodata are
 * linked to run at $A000 and extracted by the Makefile into LOGO.BNK,
 * which the program loads into RAM bank N at startup (see core/bank.h).
 *
 * The last 4 bytes of each bank hold a signature written by
 * x16-kit/banks/pack_banks.py, so code may use at most $1FFC bytes per bank.
 */

__basic_zp_start = 0x0002;
__basic_zp_end = 0x0080;

MEMORY {
    ram (rw) : ORIGIN = 0x0801, LENGTH = 0x96ff
    bankwin  : ORIGIN = 0xA000, LENGTH = 0x1ffc
}

INCLUDE commodore.ld

SECTIONS {
    /* load addresses are arbitrary (just distinct); only run addresses
       matter, and each section is copied out separately */
    OVERLAY 0xA000 : AT (0x10000) {
        .bank1 { *(.bank1.text .bank1.text.* .bank1.rodata .bank1.rodata.*) }
        .bank2 { *(.bank2.text .bank2.text.* .bank2.rodata .bank2.rodata.*) }
        .bank3 { *(.bank3.text .bank3.text.* .bank3.rodata .bank3.rodata.*) }
        .bank4 { *(.bank4.text .bank4.text.* .bank4.rodata .bank4.rodata.*) }
        /* bank 5: the turtle sprite images (copied to VRAM at start-up,
           then the RAM below $A820 is the motion table: services/
           motion.h), then the motion task's code (x16/motion.s, Step 9d:
           out of low RAM) */
        .bank5 { KEEP(*(.bank5.images)) *(.bank5.text .bank5.text.* .bank5.rodata .bank5.rodata.*) }
        .bank6 { *(.bank6.text .bank6.text.* .bank6.rodata .bank6.rodata.*) }
        /* bank 7 also holds a little data (.bank7.data: core/repl.c) */
        .bank7 { *(.bank7.text .bank7.text.* .bank7.rodata .bank7.rodata.* .bank7.data .bank7.data.*) }
        .bank8 { *(.bank8.text .bank8.text.* .bank8.rodata .bank8.rodata.*) }
        /* bank 9 also holds a little data (.bank9.data: core/unwind.c) */
        .bank9 { *(.bank9.text .bank9.text.* .bank9.rodata .bank9.rodata.* .bank9.data .bank9.data.*) }
        .bank10 { *(.bank10.text .bank10.text.* .bank10.rodata .bank10.rodata.*) }
        /* bank 11 also holds data written at run time (.bank11.data: the
           names and modes files were opened with, x16/filepos.c) */
        .bank11 { *(.bank11.text .bank11.text.* .bank11.rodata .bank11.rodata.* .bank11.data .bank11.data.*) }
        .bank12 { *(.bank12.text .bank12.text.* .bank12.rodata .bank12.rodata.*) }
        .bank13 { *(.bank13.text .bank13.text.* .bank13.rodata .bank13.rodata.*) }
        /* bank 14 also holds data written at run time (.bank14.data:
           the turtles' stored state, services/turtles.c) */
        .bank14 { *(.bank14.text .bank14.text.* .bank14.rodata .bank14.rodata.* .bank14.data .bank14.data.*) }
        /* and bank 15: the file HAL's state (x16/file.c) */
        .bank15 { *(.bank15.text .bank15.text.* .bank15.rodata .bank15.rodata.* .bank15.data .bank15.data.*) }
        /* bank 16 (Step 9): turtle motion and lines */
        .bank16 { *(.bank16.text .bank16.text.* .bank16.rodata .bank16.rodata.* .bank16.data .bank16.data.*) }
        /* bank 17 (Step 9): WHEN handlers */
        .bank17 { *(.bank17.text .bank17.text.* .bank17.rodata .bank17.rodata.* .bank17.data .bank17.data.*) }
        /* bank 18: SORT, later MAP FILTER ... in C (prims/sort.c) */
        .bank18 { *(.bank18.text .bank18.text.* .bank18.rodata .bank18.rodata.* .bank18.data .bank18.data.*) }
        /* bank 19: CASCADE (prims/cascade.c) */
        .bank19 { *(.bank19.text .bank19.text.* .bank19.rodata .bank19.rodata.* .bank19.data .bank19.data.*) }
        /* bank 20: the line editor (x16/console.c) */
        .bank20 { *(.bank20.text .bank20.text.* .bank20.rodata .bank20.rodata.* .bank20.data .bank20.data.*) }
        /* bank 21: file positions (x16/filepos.c) */
        .bank21 { *(.bank21.text .bank21.text.* .bank21.rodata .bank21.rodata.* .bank21.data .bank21.data.*) }
        /* bank 22: the sound engine's voices and their 60 Hz task */
        .bank22 { *(.bank22.text .bank22.text.* .bank22.rodata .bank22.rodata.* .bank22.data .bank22.data.*) }
        /* bank 23: songs (code, then its state; the patterns after it) */
        .bank23 { *(.bank23.text .bank23.text.* .bank23.rodata .bank23.rodata.* .bank23.data .bank23.data.*) }
        /* bank 24: the drum kit (sound module) */
        .bank24 { *(.bank24.text .bank24.text.* .bank24.rodata .bank24.rodata.* .bank24.data .bank24.data.*) }
        /* bank 25: the 640x480 mode, a module (2026-12-26) */
        .bank25 { *(.bank25.text .bank25.text.* .bank25.rodata .bank25.rodata.* .bank25.data .bank25.data.*) }
        /* banks 26-32: Forth's core, in a build with it (make LOGO_FORTH=1;
           src/forth/logo_forth_banks.h); empty, so left out, otherwise */
        .bank26 { *(.fsys1.text .fsys1.text.* .fsys1.rodata .fsys1.rodata.* .fsys1.data .fsys1.data.*) }
        .bank27 { *(.fsys2.text .fsys2.text.* .fsys2.rodata .fsys2.rodata.* .fsys2.data .fsys2.data.*) }
        .bank28 { *(.fsys3.text .fsys3.text.* .fsys3.rodata .fsys3.rodata.* .fsys3.data .fsys3.data.*) }
        .bank29 { *(.fsys4.text .fsys4.text.* .fsys4.rodata .fsys4.rodata.* .fsys4.data .fsys4.data.*) }
        .bank30 { *(.fsys5.text .fsys5.text.* .fsys5.rodata .fsys5.rodata.* .fsys5.data .fsys5.data.*) }
        .bank31 { *(.fhdr.text .fhdr.text.* .fhdr.rodata .fhdr.rodata.* .fhdr.data .fhdr.data.* .ffar.text .ffar.text.* .ffar.rodata .ffar.rodata.* .ffar.data .ffar.data.*) }
        .bank32 { *(.fkernel.text .fkernel.text.* .fkernel.rodata .fkernel.rodata.*) }
    } >bankwin
}

ASSERT(SIZEOF(.bank1) <= 0x1ffc, "code bank 1 is full")
ASSERT(SIZEOF(.bank2) <= 0x1ffc, "code bank 2 is full")
ASSERT(SIZEOF(.bank3) <= 0x1ffc, "code bank 3 is full")
ASSERT(SIZEOF(.bank4) <= 0x1ffc, "code bank 4 is full")
ASSERT(SIZEOF(.bank5) <= 0x1ffc, "bank 5 (images and motion code) is full")
ASSERT(SIZEOF(.bank6) <= 0x1ffc, "code bank 6 is full")
ASSERT(SIZEOF(.bank7) <= 0x1ffc, "code bank 7 is full")
ASSERT(SIZEOF(.bank8) <= 0x1ffc, "code bank 8 is full")
ASSERT(SIZEOF(.bank9) <= 0x1ffc, "code bank 9 is full")
ASSERT(SIZEOF(.bank10) <= 0x1ffc, "code bank 10 is full")
ASSERT(SIZEOF(.bank11) <= 0x1ffc, "code bank 11 is full")
ASSERT(SIZEOF(.bank12) <= 0x1ffc, "code bank 12 is full")
ASSERT(SIZEOF(.bank13) <= 0x1ffc, "code bank 13 is full")
ASSERT(SIZEOF(.bank14) <= 0x1ffc, "code bank 14 is full")
ASSERT(SIZEOF(.bank15) <= 0x1ffc, "code bank 15 is full")
ASSERT(SIZEOF(.bank16) <= 0x1ffc, "code bank 16 is full")
ASSERT(SIZEOF(.bank17) <= 0x1ffc, "code bank 17 is full")
ASSERT(SIZEOF(.bank18) <= 0x1ffc, "code bank 18 is full")
ASSERT(SIZEOF(.bank19) <= 0x1ffc, "code bank 19 is full")
ASSERT(SIZEOF(.bank20) <= 0x1ffc, "code bank 20 is full")
ASSERT(SIZEOF(.bank21) <= 0x1ffc, "code bank 21 is full")
ASSERT(SIZEOF(.bank22) <= 0x1ffc, "code bank 22 is full")
ASSERT(SIZEOF(.bank23) <= 0x1ffc - 2048, "code bank 23 is full (2 KB kept for patterns)")
ASSERT(SIZEOF(.bank24) <= 0x1ffc, "code bank 24 is full")
ASSERT(SIZEOF(.bank25) <= 0x1ffc, "code bank 25 is full")
ASSERT(SIZEOF(.bank26) <= 0x1ffc, "Forth's bank 26 is full")
ASSERT(SIZEOF(.bank27) <= 0x1ffc, "Forth's bank 27 is full")
ASSERT(SIZEOF(.bank28) <= 0x1ffc, "Forth's bank 28 is full")
ASSERT(SIZEOF(.bank29) <= 0x1ffc, "Forth's bank 29 is full")
ASSERT(SIZEOF(.bank30) <= 0x1ffc, "Forth's bank 30 is full")
ASSERT(SIZEOF(.bank31) <= 0x1ffc, "Forth's bank 31 is full")
ASSERT(SIZEOF(.bank32) <= 0x1ffc, "Forth's bank 32 is full")
/* the patterns: from the end of bank 23's code and data to $BFFC */
__song_store = ADDR(.bank23) + SIZEOF(.bank23);

/* The heap's bank table (heap.c heap_banks, read by core/raw_x16.s on
   every heap access) sits at the top of the BASIC area, $9EE0-$9EFF:
   inside one page, wherever resident code ends (crossing a page costs a
   cycle a lookup; 2026-12-27, when 12 bytes of resident growth moved
   it across one), and costing no room, as it left resident RAM for it.
   Not cleared at start-up: heap.c reads only the entries it has set. */
heap_banks = 0x9ee0;

/* Initial soft stack address: just below it (grows down). */
__stack = 0x9ee0;

OUTPUT_FORMAT {
    SHORT(ORIGIN(ram))
    TRIM(ram)
}
