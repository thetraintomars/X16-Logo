"""banks_config.py — the Forth prototype's settings for
x16-kit/banks/check_banks.py"""

# resident code that enters a bank: the frames and the calls from Forth
# into C (resident.s), and the far calls between code banks
ALLOWED = {"forth_execute", "f_guard", "f_sys", "r_farcall", "r_execute",
           "print_n_far", "print_u_far", "words_far", "init_far",
           "on_error_far", "sys3_far",
           # main.c's helpers that reach the code and data banks
           "cb_peek", "cb_poke", "cb_copy", "d_peek", "d_poke"}
