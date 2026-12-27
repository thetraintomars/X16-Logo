"""banks_config.py — X16 Logo's settings for x16-kit/banks/check_banks.py
(bank.h's rules; the Makefile runs it after every X16 link)."""

# the resident FAR wrappers (core/far.c and a few others)
ALLOWED = {"treeify_list", "angle_big", "err_too_big", "macro_check", "goto_jump", "scrunch_op", "pixel_pos", "p_setscrunch", "p_scrunch", "p_fulltext", "p_arity", "con_readline", "prefix_apply", "fixed_primitive", "proc_cache", "repl_run", "prim_call", "turtle_start",
           "array_item", "list_to_array", "array_to_list", "reader_parse", "proc_define",
           "template_setup", "print_obj",
           "loop_start", "loop_step",
           "num_parse", "num_format",
           "proc_autoload", "vararg_setup",
           "test_get", "catch_start", "unwind_to", "throw_find", "catch_error", "catch_wanted",
           "err_stopped", "snd_shutdown_x16", "check_redefine",
           "hal_fopen", "hal_freadline", "hal_fclose", "hal_fgetc", "hal_ftell", "hal_fseek", "file_opened", "start_vars",
           "hal_dir_open", "hal_dir_next", "hal_dir_close", "hal_fdelete",
           "logo_setup", "err_where", "err_obj", "err_prim_name",
           "turtle_pixel", "turtle_select", "turtle_each", "turtle_resize",
           "hi_clear", "hi_read", "hi_span", "hi_scan", "hi_leaves", "hi_solid", "gfx_plot", "gfx_line",
           "gfx_set_mode", "gfx_hires_colors", "gfx_dither", "turtles_set", "turtles_who", "shape_arg", "shape_obj", "gfx_read_far", "fill_at", "mouse_start", "vs_start", "voices_quiet_far", "voices_busy_far", "song_op", "tiles_op", "module_setup", "module_missing", "module_op", "sound_stop_all", "err_too_long", "write_room", "write_failed", "hal_room_for", "snd_sum_regs_far", "turtle_outline", "edit_fill", "edit_op", "edit_hide",
           "test_reports",   # the test build's end-of-run reports (main.c)
           # Step 9, turtle motion (services/motion.h)
           "motion_set", "motion_screen", "motion_stop_all", "motion_drain", "motion_irq_start",
           "turtle_aim", "turtle_trail", "turtle_line", "turtle_motion_push",
           "when_poll", "when_take", "tiles_redraw", "screen_set", "sort_step", "hof", "cond_start", "cond_step", "case_cond", "p_parse", "p_runparse", "current_line", "dbg_hook", "pause_op", "cascade_step", "drum_of", "kit_step", "pitch_far", "repeat_next_slow", "dont_say", "turtle_pos_of", "maths_atan2", "num_mul_overflow_far",
           "vs_irq",  # vs_irq: the 60 Hz dispatcher's entry (src/hal/x16/vsync.s)
           "motion_task"}  # bank 5; vs_irq maps the bank first (x16/motion.s)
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
