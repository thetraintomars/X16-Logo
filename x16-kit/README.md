# x16-kit

Parts of X16 Logo that other Commander X16 and llvm-mos projects can
use on their own. Each folder is complete: its own README, code, test
and example, under the MIT licence in `LICENSE`. Take only the folder
you need.

X16 Logo builds these parts from here, so the kit and the program are
always the same code.

| Folder | What it is |
|---|---|
| [float](float/README.md) | Smaller int → float and float comparison helpers for llvm-mos (saves about 1.8 KB in any program that uses floats) |
| [emutest](emutest/README.md) | Golden-output tests, real-speed timing, instruction profiles and screenshots of X16 programs in x16emu |
| [banks](banks/README.md) | Running C code from banked RAM with llvm-mos: the call wrappers, loading the banks, and a checker for the rules |
| [gfx](gfx/README.md) | Bitmap graphics: 320×240 in 256 colours and 640×480 in 4 with dithering, the same code on the X16 and on a PC |
| [vsync](vsync/README.md) | A 60 Hz interrupt dispatcher: a program's background tasks, once a frame, with the rules for writing them |
| [psg](psg/README.md) | VERA's PSG: tones, a background queue of notes played by a 60 Hz task, and 16 voices with waves and envelopes; a PC stand-in with the same checksum |
| [fm](fm/README.md) | The YM2151 through the ROM: FMPLAY note strings, the ROM's instruments, a background queue of notes, and 8 voices with instruments of their own and the LFO |
| [input](input/README.md) | The mouse, sampled by a 60 Hz task so no press is lost, and the joysticks |
| [turtle](turtle/README.md) | Turtle graphics on gfx: fixed-point moves and turns (exact at whole degrees), WRAP/WINDOW/FENCE, pen modes, hooks for a program's own turtles |
| [sprite](sprite/README.md) | VERA's 128 sprites: attributes whole or one at a time, images into VRAM, a VRAM allocator; collisions (VERA's and by boxes); sprites that move by themselves (a 60 Hz task: velocities, wrap, stop or bounce at the edges) |
| [edit](edit/README.md) | A full-screen text editor: 80×60 characters, nano-style keys, a 32 KB gap buffer in RAM banks, cut, copy, paste and find |
| [console](console/README.md) | A text console over the bitmap: the whole screen or a strip under the graphics, 80×60 or 40×30, a line editor with history, a pager |
| [dos](dos/README.md) | The drive: its status, CMDR-DOS commands, directory listings by folder and pattern |
| [song](song/README.md) | Songs: patterns of steps played in the background on psg's and fm's voices, and a drum kit (the ROM's FM drums, or any voice) |

More are planned: the cartridge kit, once it has been tried on a real
cartridge (see `../docs/MODULES.md`). Each folder will
be released as its own project later.
