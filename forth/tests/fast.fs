\ fast.fs: FAST and BANKED: data in the fast area (8 KB of ordinary RAM,
\ below $A000) or in data space (24 KB, banked: $A000 and up)
here 40960 u< . fast here 40960 u< . banked cr
fast variable fv 5 fv ! fv @ . fv 40960 u< .
create ft 10 , 20 , ft cell+ @ . banked cr
variable bv 7 bv ! bv @ . bv 40960 u< . cr
fast unused 8000 > . unused 8192 > . banked unused 20000 > . cr
\ compiled: a fast variable is plain RAM
: inc-fv 1 fv +! ; inc-fv inc-fv fv @ . cr
\ MARKER: both places as they were, and BANKED in use again
fast here banked here marker gone fast 100 allot banked 200 allot gone
here = . fast here = . banked here 40960 u< . cr
\ a fast area full: its own error
fast :noname unused 1+ allot ; catch . banked cr
