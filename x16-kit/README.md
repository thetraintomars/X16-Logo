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

More are planned: the banked-code kit and the cartridge kit (see
`../docs/MODULES.md`). Each folder will
be released as its own project later.
