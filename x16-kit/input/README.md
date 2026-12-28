# input — the mouse and joysticks for the Commander X16

The mouse sampled once a frame by a 60 Hz task (on x16-kit/vsync), so a
quick press between two looks isn't lost: its position, the buttons
held, the last press and where it was. The joysticks: the KERNAL's
JOYSTICK_GET, made active-high, with names for the buttons. From X16
Logo (MOUSEPOS CLICKPOS BUTTONP BUTTON JOYSTICK), which builds from this
folder (its settings: `../../src/input_config.h`), as X16 Forth does
(`../../forth/src/input_config.h`). On a PC, `input_host.c` stands in: a
mouse and joysticks that stay where the program puts them, for its tests.

**Status (2026-12-28):** done; Tim's order: after sound, before the
turtle, as games want it.

## The API (input.h)

| | |
|---|---|
| `mouse_on(cols, rows)` | the KERNAL's pointer (sprite 0) over a screen of cols × rows 8-pixel cells (40 × 30 for 320x240, 80 × 60 for 640x480), sampled by the task; it starts in the middle. Again when on: the range only (a new screen mode) |
| `mouse_off()` | the pointer hidden, the sampling stopped |
| `mouse_read(&m, take_click)` | a `struct mouse_state`: `x`, `y` (pixels), `buttons` (bit 0 left, 1 right, 2 middle), `click` (the last press: 1 left, 2 right, 3 middle, 0 none; taken if `take_click`), `cx`, `cy` (where it was) |
| `joy_read(n, &held)` | joystick n (0 the keyboard, 1-4 SNES-style controllers): false if none; else the buttons held, `JOY_RIGHT JOY_LEFT JOY_DOWN JOY_UP JOY_START JOY_SELECT JOY_Y JOY_B JOY_R JOY_L JOY_X JOY_A` |
| `ms_on`, `ms_clicks` | the mouse is on; the presses so far (for a program's own events) |
| `mouse_task()`, `mouse_task_reset()` | the 60 Hz task, for the program's `vs_tasks` and `vs_tasks_reset` |
| `input_host_mouse(x, y, buttons)`, `input_host_joy(n, held)` | on a PC: the stand-in's mouse (a press of the first button held), and joystick n (`0xFFFF`: none) |

The keyboard's joystick (0) counts as connected only once a key has been
used: the KERNAL's rule.

## Settings (input_config.h, optional)

`INPUT_BANK` (input.c's bank; resident if not set), `INPUT_ON_BANK`
(`mouse_on` and `mouse_off` alone, default `INPUT_BANK`: Logo keeps them
in its bank 11, where there was room), `INPUT_TASK_SECTION`,
`INPUT_STATE` (a low-RAM address for the mouse's 12 bytes), `INPUT_CLICKS`
(one for the press count), `INPUT_ON_START()` (default `vs_install()`).
`input_place.h` says what each means; the file is read by the assembler
too, so only `#define`s (and C declarations under `!__ASSEMBLER__`).

## Files

| File | What |
|---|---|
| `input.h`, `input_place.h` | the API; the settings |
| `input.c` | the mouse's C side and the joysticks (X16) |
| `input_task.S` | the mouse's 60 Hz task (X16) |
| `input_host.c` | the PC stand-in |
| `example/look.c`, `example/look.h`, `example/tasks.s` | the mouse turned on, sampled and read, its range changed, the joysticks read, the mouse off |
| `test/test_input.c` | the same on a PC (both must print `example/tests/look.expected`), and the stand-in's own checks |
| `test.sh` | both (`make kit-test` in X16 Logo) |

Needs x16-kit/vsync on the X16. With nobody at the mouse, the tests can
check only the pointer where it starts and nothing pressed; a press is
for trying by hand.
