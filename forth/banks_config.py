"""banks_config.py — the Forth prototype's settings for
x16-kit/banks/check_banks.py"""

# resident code that enters a bank: the frames and the calls from Forth
# into C (resident.s), and the far calls between code banks
ALLOWED = {"forth_execute", "f_guard", "f_sys", "r_farcall", "r_execute",
           "r_catch",
           # x16-kit/gfx's resident entry points (they map its banks)
           "gfx_plot", "gfx_line", "gfx_clear", "gfx_set_mode", "gfx_hires_colors",
           "gfx_dither", "gfx_hi_read", "gfx_hi_span", "gfx_hi_scan",
           "gfx_hi_leaves", "gfx_hi_solid",
           # the X16 words' entry (resident.s), the 60 Hz tasks (vstasks.s)
           "f_x16", "fx_slow", "vs_tasks", "vs_tasks_reset",   # (fx_slow: f_x16's own, fx16.s)
           # x16-kit/turtle: copies the images from their bank
           "spr_load_images",
           "words_far", "init_far",
           "on_error_far", "sys3_far",
           # main.c's helpers that reach the code and data banks
           "cb_peek", "cb_poke", "cb_copy", "d_peek", "d_poke",
           # x16-kit/console's ways into its line editor and layouts (bank 6)
           "con_readline", "screen_set"}
