# examples

Logo programs that show what X16 Logo can do, each checked against
UCBLogo 6.2.5.

- `tictactoe.lg` — unbeatable tic-tac-toe by minimax, after chapter 11 of
  Graham Hutton, *Programming in Haskell* (2nd ed., CUP 2016); an
  independent Logo version written from the chapter's description, not
  a transcription of its code. `play` to play (you are O). Correct, and
  identical to UCBLogo, but slow on the X16 as written: about 0.5 s per
  grid examined, so the first reply would take hours (see docs/NEXT.md).
