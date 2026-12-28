/* vsync_config.h — X16 Logo's settings for x16-kit/vsync (its vsync.S
   says what each means): vs_install in code bank 11 (BANK_VSYNC) with
   the tasks it resets, and the dispatcher's variables in golden RAM
   (core/memmap.h). Logo's task list is src/hal/x16/vstasks.s. */
#define VS_INSTALL_SECTION .bank11.text.vsync
#define VS_OLD_VEC 0x0455
#define VS_SAVE 0x0457
#define VS_ON 0x047C
