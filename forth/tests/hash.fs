\ hash.fs: the names' hash (hdr18.c, resident.s r_find): words found in
\ their buckets, any case, the newest first; MARKER and a definition
\ taken back leave the buckets right when their places are used again
: h1 1 ; : h2 2 ; : h3 3 ; : H1 11 ; h1 . H2 . h3 . cr
\ forgotten: gone, and the old ones still found
marker gone : aa 10 ; : bb 20 ; : cc 30 ; : h2 22 ; aa bb + cc + . h2 . cr
gone h2 . [defined] aa . [defined] cc . cr
\ the same places used again by other names (other buckets): each found,
\ the forgotten ones not
: zz 7 ; : yy 8 ; : xx 9 ; zz yy + xx + . [defined] aa . [defined] bb . h1 . cr
\ taken back after an error: the half-made word isn't found; the older one is
: h3 1 nosuchword ;
h3 . [defined] zz . cr
\ words from the start and the end of the kernel and the system's tables
[defined] dup [defined] DROP and [defined] fillpoly and [defined] far-buffer: and . cr
