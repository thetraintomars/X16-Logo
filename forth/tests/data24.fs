\ data24.fs: data space is 24 KB, $A000-$FFFF in three 8 KB pages (banks
\ 26-28); cells split across two pages ($BFFF, $DFFF) and everything
\ that crosses a page's edge
\ a cell split across pages: its bytes in two banks
1234 $BFFF !  $BFFF @ .  $BFFF c@ . $C000 c@ . cr
-1 $BFFF +!  $BFFF @ . cr
\ compiled: a split cell isn't fused (the word goes through r_split), the
\ rest of the third page is
: sp! $DFFF ! ; : sp@ $DFFF @ ; : sp+! $DFFF +! ;
777 sp! sp@ . 3 sp+! sp@ . $DFFF c@ . $E000 c@ . cr
: hi! $E123 ! ; : hi@ $E123 @ ; : hic@ $E123 c@ ;
4321 hi! hi@ . hic@ . cr
\ FILL, MOVE, TYPE across the edges
$BFFA 12 char x fill $BFFA 12 type cr
$BFFA $DFF8 12 move $DFF8 12 type cr
65 $BFFE c! 66 $BFFF c! 67 $C000 c! 68 $C001 c! $BFFE 4 type cr
\ the size: UNUSED, PAD at the top, a big ALLOT and its far end used
unused 24000 > . pad . cr
unused 100 - allot here . 42 here 2 - ! here 2 - @ . cr
