/* forth.ld — the Forth prototype: llvm-mos's cx16 PRG layout plus
   nineteen banks run at $A000: 1-6 the interpreter, the compiler and the
   words written in C (6 with x16-kit/gfx), 7 the sound engines (x16-kit/
   psg's and fm's voices, song's drum kit), 8 the sound words with psg's
   tones and fm's PLAY, 9 the song words, 10 x16-kit/song's player and
   its store, 11 the turtle words with x16-kit/turtle, 12 the turtle's
   images (data: build.sh packs TURTLES.BIN as it), 13 x16-kit/gfx's
   640x480 (9 has some sprite words), 14 x16-kit/edit (EDIT's editor), 15 x16-kit/gfx's
   fill side (flood, text, polygons) and the turtles' store, 16 the sprite
   words with x16-kit/sprite's motion and the moving turtles, 17 the file
   system's words with x16-kit/dos, 18 EDIT's words, 19 the kernel
   (the first code bank). Forth's core, which X16 Logo will link too,
   names its own sections (.fsys1-5 for sys.c-sys5.c, .fhdr for hdr18.c,
   .ffar for far17.c, .fkernel for kernel.s), so each program's script
   puts them in its banks: here 1-5, 18, 17 and 19. Based on x16-kit/banks's
   example.ld. */

__basic_zp_start = 0x0002;
__basic_zp_end = 0x0080;

MEMORY {
    ram (rw) : ORIGIN = 0x0801, LENGTH = 0x96ff
    bankwin  : ORIGIN = 0xA000, LENGTH = 0x1ffc
}

INCLUDE commodore.ld

SECTIONS {
    OVERLAY 0xA000 : AT (0x10000) {
        .bank1 { *(.bank1.text .bank1.text.* .bank1.rodata .bank1.rodata.* .bank1.data .bank1.data.* .fsys1.text .fsys1.text.* .fsys1.rodata .fsys1.rodata.* .fsys1.data .fsys1.data.*) }
        .bank2 { *(.bank2.text .bank2.text.* .bank2.rodata .bank2.rodata.* .bank2.data .bank2.data.* .fsys2.text .fsys2.text.* .fsys2.rodata .fsys2.rodata.* .fsys2.data .fsys2.data.*) }
        .bank3 { *(.bank3.text .bank3.text.* .bank3.rodata .bank3.rodata.* .bank3.data .bank3.data.* .fsys3.text .fsys3.text.* .fsys3.rodata .fsys3.rodata.* .fsys3.data .fsys3.data.*) }
        .bank4 { *(.bank4.text .bank4.text.* .bank4.rodata .bank4.rodata.* .bank4.data .bank4.data.* .fsys4.text .fsys4.text.* .fsys4.rodata .fsys4.rodata.* .fsys4.data .fsys4.data.*) }
        .bank5 { *(.bank5.text .bank5.text.* .bank5.rodata .bank5.rodata.* .bank5.data .bank5.data.* .fsys5.text .fsys5.text.* .fsys5.rodata .fsys5.rodata.* .fsys5.data .fsys5.data.*) }
        .bank6 { *(.bank6.text .bank6.text.* .bank6.rodata .bank6.rodata.* .bank6.data .bank6.data.*) }
        .bank7 { *(.bank7.text .bank7.text.* .bank7.rodata .bank7.rodata.* .bank7.data .bank7.data.*) }
        .bank8 { *(.bank8.text .bank8.text.* .bank8.rodata .bank8.rodata.* .bank8.data .bank8.data.*) }
        .bank9 { *(.bank9.text .bank9.text.* .bank9.rodata .bank9.rodata.* .bank9.data .bank9.data.*) }
        .bank10 { *(.bank10.text .bank10.text.* .bank10.rodata .bank10.rodata.* .bank10.data .bank10.data.*) }
        .bank11 { *(.bank11.text .bank11.text.* .bank11.rodata .bank11.rodata.* .bank11.data .bank11.data.*) }
        /* (bank 12: no code, the turtle's images: build.sh packs them) */
        .bank13 { *(.bank13.text .bank13.text.* .bank13.rodata .bank13.rodata.* .bank13.data .bank13.data.*) }
        .bank14 { *(.bank14.text .bank14.text.* .bank14.rodata .bank14.rodata.* .bank14.data .bank14.data.*) }
        .bank15 { *(.bank15.text .bank15.text.* .bank15.rodata .bank15.rodata.* .bank15.data .bank15.data.*) }
        .bank16 { *(.bank16.text .bank16.text.* .bank16.rodata .bank16.rodata.* .bank16.data .bank16.data.*) }
        .bank17 { *(.bank17.text .bank17.text.* .bank17.rodata .bank17.rodata.* .bank17.data .bank17.data.* .ffar.text .ffar.text.* .ffar.rodata .ffar.rodata.* .ffar.data .ffar.data.*) }
        .bank18 { *(.bank18.text .bank18.text.* .bank18.rodata .bank18.rodata.* .bank18.data .bank18.data.* .fhdr.text .fhdr.text.* .fhdr.rodata .fhdr.rodata.* .fhdr.data .fhdr.data.*) }
        .bank19 { *(.bank19.text .bank19.text.* .bank19.rodata .bank19.rodata.* .fkernel.text .fkernel.text.* .fkernel.rodata .fkernel.rodata.*) }
    } >bankwin
}

ASSERT(SIZEOF(.bank1) <= 0x1ffc, "bank 1 is full")
ASSERT(SIZEOF(.bank2) <= 0x1ffc, "bank 2 is full")
ASSERT(SIZEOF(.bank3) <= 0x1ffc, "bank 3 is full")
ASSERT(SIZEOF(.bank4) <= 0x1ffc, "bank 4 is full")
ASSERT(SIZEOF(.bank5) <= 0x1ffc, "bank 5 is full")
ASSERT(SIZEOF(.bank6) <= 0x1ffc, "bank 6 is full")
ASSERT(SIZEOF(.bank7) <= 0x1ffc, "bank 7 is full")
ASSERT(SIZEOF(.bank8) <= 0x1ffc, "bank 8 is full")
ASSERT(SIZEOF(.bank9) <= 0x1ffc, "bank 9 is full")
ASSERT(SIZEOF(.bank10) <= 0x1ffc, "bank 10 is full")
ASSERT(SIZEOF(.bank11) <= 0x1ffc, "bank 11 is full")
ASSERT(SIZEOF(.bank13) <= 0x1ffc, "bank 13 is full")
ASSERT(SIZEOF(.bank14) <= 0x1ffc, "bank 14 is full")
ASSERT(SIZEOF(.bank15) <= 0x1ffc, "bank 15 is full")
ASSERT(SIZEOF(.bank16) <= 0x1ffc, "bank 16 is full")
ASSERT(SIZEOF(.bank17) <= 0x1ffc, "bank 17 is full")
ASSERT(SIZEOF(.bank18) <= 0x1ffc, "bank 18 is full")
ASSERT(SIZEOF(.bank19) <= 0x1ffc, "bank 19 is full")

/* x16-kit/song's pattern store: the rest of bank 10 (song_config.h) */
__song_store = ADDR(.bank10) + SIZEOF(.bank10);

__stack = 0x9f00;

OUTPUT_FORMAT {
    SHORT(ORIGIN(ram))
    TRIM(ram)
}
