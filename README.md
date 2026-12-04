# X16 Logo

An educational implementation of the **Logo** programming language for the
[Commander X16](https://www.commanderx16.com/), with turtle graphics on the
VERA video chip, sound on the VERA PSG and YM2151, and the full set of word,
list, variable and procedure primitives (UCBLogo dialect).

> **Status:** Step 1 of 8: toolchain and hardware smoke test. See
> [docs/PLAN.md](docs/PLAN.md) for the architecture and roadmap.

## Requirements

| Tool | Version | Notes |
|---|---|---|
| [llvm-mos-sdk](https://github.com/llvm-mos/llvm-mos-sdk/releases) | v23.4.0+ | Default location `~/opt/llvm-mos` |
| [x16emu](https://github.com/X16Community/x16-emulator/releases) | R49+ | Only needed for `make run` / `make emu-test` |
| Host C compiler | clang or gcc with C2x | For the host test build |
| GNU make, bash | | |

Install llvm-mos (macOS shown; use `llvm-mos-linux.tar.xz` on Linux):

```sh
mkdir -p ~/opt
curl -L https://github.com/llvm-mos/llvm-mos-sdk/releases/latest/download/llvm-mos-macos.tar.xz \
  | tar -xJ -C ~/opt
xattr -dr com.apple.quarantine ~/opt/llvm-mos   # macOS only
```

Then point the build at your tools:

```sh
cp config.local.mk.example config.local.mk   # edit paths
```

## Building

```sh
make            # build both targets
make x16        # → build/x16/LOGO.PRG
make host       # → build/host/logo (native, with ASan/UBSan)
make test       # host build + test suite
make run        # launch LOGO.PRG in x16emu
make emu-test   # unattended run in x16emu, checks for SELFTEST PASS
make size       # section sizes of the X16 build
```

To run on real hardware, copy `build/x16/LOGO.PRG` to the SD card and
`LOAD "LOGO.PRG"` then `RUN`.

### Host build environment variables

| Variable | Effect |
|---|---|
| `LOGO_BANKS=64` | Simulate a 512 KB machine (default 256 = 2 MB) |
| `LOGO_SCREEN=out.ppm` | Save the 320×240 graphics screen on exit |
| `LOGO_TRACE_SND=1` | Log sound calls to stdout |

## Layout

```
docs/            plan and design notes
src/main.c       entry point
src/core/        portable interpreter core (Step 2+)
src/prims/       Logo primitives, one overlay bank each on X16 (Step 3+)
src/hal/hal.h    hardware abstraction interface
src/hal/x16/     Commander X16 implementation (VERA, PSG, KERNAL, banks)
src/hal/host/    native implementation for testing
lib/             Logo-language library procedures
tests/           golden-output tests
tools/           test and emulator scripts
.github/         CI: builds both targets and runs tests on every push
```

## License

MIT — see [LICENSE](LICENSE).
