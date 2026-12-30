"""banks_config.py — X16 Logo's settings for x16-kit/banks/check_banks.py
(bank.h's rules; the Makefile runs it after every X16 link)."""

# the resident FAR wrappers (core/far.c and a few others)
ALLOWED = {
    # wrappers still written in C: the busy ones, kept fast (2026-12-27:
    # the rest are 6-byte FAR_STUBs through far_tramp, which the checker
    # verifies on its own)
    "template_setup", "loop_step", "num_parse", "hof", "angle_big", "gfx_plot",
    # wrappers whose constant inputs link-time optimisation passes on
    # into the target (a stub would grow the banks more than it saves)
    "con_readline", "hal_freadline", "hal_dir_next", "turtle_aim",
    # wrappers that do more than pass the call on
    "treeify_list", "err_too_big", "p_setscrunch", "p_scrunch", "prim_call",
    "turtle_start", "err_stopped", "snd_shutdown_x16", "hal_fopen",
    "turtle_pixel", "turtle_each", "gfx_hi_read", "gfx_hi_span", "gfx_clear",
    "gfx_hi_scan", "gfx_hi_leaves", "gfx_hi_solid", "gfx_line", "gfx_set_mode",
    "gfx_hires_colors", "gfx_dither", "vs_start", "voices_quiet_far",
    "voices_busy_far", "module_missing", "turtle_outline", "edit_hide",
    "test_reports", "motion_set", "motion_screen", "motion_stop_all",
    "motion_drain", "tiles_redraw", "p_parse", "p_runparse",
    "vs_tasks",     # Logo's 60 Hz tasks, from x16-kit/vsync's vs_irq (x16/vstasks.s)
    "motion_task",  # bank 5; vs_irq maps the bank first (x16/motion.s)
    # Forth's core (make LOGO_FORTH=1): its frames and calls into C
    # (forth/src/resident.s), its stubs and helpers into its banks
    # (forth/banks_config.py has the same)
    "forth_execute", "f_guard", "f_sys", "r_farcall", "r_execute", "r_catch",
    "words_far", "init_far", "on_error_far", "sys3_far",
    "cb_peek", "cb_poke", "cb_copy", "d_peek", "d_poke",
    # src/forth/lforth.s: from compiled code, whose code bank is mapped,
    # into the fast pixels every code bank holds (kernel.s lk_setpixel)
    "f_x16",
}
# functions whose address is taken into the primitive table are called
# through prim_call; anything else in a bank must be reached the same way

STACK_TOP = 0x9EE0   # __stack in src/hal/x16/logo.ld, below heap_banks
STACK_MIN = 1024     # parser, printer and EQUALP recurse on this stack

# llvm-mos runtime routines that copy work another resident routine
# already does (2026-12-26 memory audit): `/` and `%` on variables bring
# them in; core/divide.h's helpers use __udivmodsi4 and __udivmodhi4
# only, and number.h's num_mul_overflow replaces the 64-bit multiply
AVOIDED = {"__udivsi3": "udiv32", "__umodsi3": "umod32", "__divsi3": "sdiv32",
           "__modsi3": "smod32", "__divmodsi4": "sdiv32 and smod32",
           "__udivhi3": "udiv16", "__umodhi3": "udiv16 (or __udivmodhi4)",
           "__divhi3": "sdiv32", "__modhi3": "smod32",
           "__muldi3": "num_mul_overflow (no 64-bit products)"}

# banks with data past their linked end: bank 5's images are loaded
# from a file there, bank 23's patterns are stored there (song.c)
PAST_END_OK = {".bank5", ".bank23"}

# bank 5 starts with the turtle images (data, before its first
# function: x16/motion.s), and reads its turtle table through equates,
# not symbols
DATA_FIRST = {".bank5"}

# (heap.c's heap_banks, which raw_x16.s indexes on every heap access,
# must not cross a page: logo.ld puts it at $9EE0, so PAGE_SAFE has
# nothing to check)

# where the replacements are
AVOIDED = {k: f"{v} (core/divide.h, core/number.h)" for k, v in AVOIDED.items()}
