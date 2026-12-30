\ The words from the Forth guide's chapter 15-keys-joysticks-mouse
\ (docs/forth-guide/15-keys-joysticks-mouse.md; made by tools/check_forth_guide.py)

: slowly ( -- )  5 0 do i . 200 ms loop cr ;

: until-key ( -- )  begin ." ." 100 ms key? until key drop cr ;

: steer ( -- )
  begin
    key case
      [char] a of ." left " endof
      [char] d of ." right " endof
      [char] q of cr exit endof
    endcase
  again ;

: up? ( -- flag )  1 joystick joy-up and 0<> ;

: paint ( -- )  lores  begin button? if mousepos 7 setpixel then key? until key drop ;

variable x  variable y
: show ( colour -- )  x @ y @ rot setpixel ;
: nudge ( buttons -- )
  dup joy-left and if -1 x +! then
  dup joy-right and if 1 x +! then
  dup joy-up and if -1 y +! then
      joy-down and if 1 y +! then ;
: game ( -- )
  lores clean  160 x !  120 y !
  begin
    0 joystick
    dup nudge  7 show
    20 ms
    joy-start and
  until ;
