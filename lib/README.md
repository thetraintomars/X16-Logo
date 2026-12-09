# lib

The Logo library: procedures written in Logo itself (`MAP`, `FILTER`,
`REDUCE`, ...), one file per procedure in `LOGOLIB/NAME.LG`. See
[LOGOLIB/README.md](LOGOLIB/README.md).

A file is loaded the first time a program uses the procedure: "I don't
know how to NAME" makes the interpreter look for `LOGOLIB/NAME.LG`
(UCBLogo's autoload). The build copies `LOGOLIB/` next to `LOGO.PRG`;
the host build reads `lib/` (or `$LOGO_FSROOT`). Test-only library files
are in `tests/LOGOLIB/`.
