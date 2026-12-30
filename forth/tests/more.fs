\ more.fs: MORE (made by make_more_test.py: the keys answered at
\ -- more -- come after the lines)
: lines ( n -- ) 0 do i . cr loop ;
\ a page (59 rows), Space; 59 more, Return: one more; Space
more 130 lines
  
.( after) cr
\ q stops it, as the STOP key does
more 200 lines
q
.( back) cr
\ paging ends at the next line: no question
100 lines
.( done) cr
