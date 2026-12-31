# dos — the Commander X16's drive: status, commands, listings

The disk drive through the KERNAL and CMDR-DOS (an SD card, or the PC
folder x16emu serves): the drive's status (its code and message), DOS
commands on the command channel, and directory listings, a folder or a
pattern at a time. From X16 Logo's DIR, FILES, DIRS and ERASEFILE, which
build from this folder (its settings: `../../src/dos_config.h`); X16
Forth's DIR, FILES, DIRS, CD and DOS" do too (`../../forth/src/dos17.c`).

**Status (2026-12-29):** done (Tim: Logo's listings, a CD, DOS commands
for the rest).

## The API (dos.h)

| | |
|---|---|
| `dos_status(msg, max)` | the drive's status code (0 OK, 1 files erased, 20 and up an error: 62 no such file, 63 it exists, 30-34 a bad command; 99 no drive), and its message (`"62,FILE NOT FOUND,00,00"`) if `msg` isn't 0 |
| `dos_command(cmd)`, `dos_command_msg(cmd, msg, max)` | a command, its status (and message) |
| `dos_dir_open(path, pattern, dirs_only)`, `dos_dir_next(name, max, &is_dir)`, `dos_dir_close()` | a listing: of folder `path` (`""` this one; changed into and back out of), the names matching `pattern`, folders only if asked |

## CMDR-DOS's commands (for `dos_command`, Forth's `DOS"`)

| Command | |
|---|---|
| `CD:name`, `CD:..`, `CD://` | into a folder, up one, the top |
| `MD:name`, `RD:name` | make a folder; remove an empty one |
| `S:name` | erase a file (a pattern erases each match on an SD card; x16emu's PC folder erases one only) |
| `R:new=old`, `C:new=old` | rename; copy |

Patterns: `?` any one character; `*` ends a pattern (everything after it
is ignored, so `*.FS` matches every name: use a start, `B*`, or `?`).

## Settings (dos_config.h, optional)

`DOS_BANK` (dos.c's code bank), `DOS_DRIVE` (8), `DOS_CMD_LFN` (15),
`DOS_DIR_LFN` (11), `DOS_CMD_MAX` (80), `DOS_CMD_BUF` (the command's
buffer, if not the C stack). `dos_place.h` says what each means.

## Files

| File | What |
|---|---|
| `dos.h`, `dos_place.h` | the API; the settings |
| `dos.c` | the X16's: the KERNAL and CMDR-DOS |
| `dos_host.c` | a PC's: a folder (`dos_host_root`), its listing, CD S MD RD, CMDR-DOS's status codes |
| `example/look.c`, `example/look.h` | commands (MD, CD, RD, a bad one, a missing folder, an erase) and listings (all, patterns, folders, a path), sorted |
| `test/test_dos.c` | the same on a PC: both must print `example/tests/look.expected` |
| `test.sh` | fills a folder twice (the PC's, the card's) and runs both (`make kit-test` in X16 Logo) |
