# UCBLogo as the reference interpreter

X16 Logo follows the Berkeley Logo (UCBLogo) dialect. A local UCBLogo is
used to check behaviour: `tools/ucb_compare.sh` runs test files through
both interpreters and shows where they differ. UCBLogo is GPL-3; it is
run as a reference only and none of its code is copied into this project
(PLAN §10). Reading its source to understand a
behaviour is fine.

## Build (macOS, terminal only)

Source: <https://github.com/jrincayc/ucblogo-code>, tag `version_6.2.5`
(commit a021543). No graphics, no wxWidgets, no docs:

    git clone https://github.com/jrincayc/ucblogo-code.git ~/opt/src/ucblogo
    cd ~/opt/src/ucblogo && git checkout version_6.2.5
    autoreconf --install
    ./configure --prefix=$HOME/opt/ucblogo --disable-wx --disable-x11 --disable-docs
    make && make install

Its own unit tests (`load "UnitTests.lg` then `RunAll` in `tests/`): 57
pass; the 29 object-system tests fail because it was built without
`--enable-objects`.

Set `UCBLOGO := $(HOME)/opt/ucblogo/bin/ucblogo` in `config.local.mk`,
or pass `UCBLOGO=...` to the tool:

    make host
    UCBLOGO=~/opt/ucblogo/bin/ucblogo tools/ucb_compare.sh build/host/logo [tests/x.lg ...]

Without file names it compares every test that doesn't draw (the
graphics-free build crashes on turtle commands). `evalstack.lg` times out
in UCBLogo (it recurses until X16 Logo's stack overflows).

## Findings (2026-12-08)

`STOP` / `OUTPUT` in 6.2.5, measured with probe programs:

| Where | UCBLogo 6.2.5 |
|---|---|
| `STOP` in `RUN`, `IF` | ends the procedure |
| `STOP` in `REPEAT` (not last instruction) | ends this round only, like *continue* (the manual says it ends the procedure; the code has done this since the 2007 import) |
| `OUTPUT` in `REPEAT` | outputs from the procedure |
| `STOP` in any template (`APPLY`, `FOREACH`) | ends that template call only |
| `OUTPUT` in a `?` or lambda template, `APPLY` used as a command | outputs from the procedure that called `APPLY` |
| `OUTPUT` in a `?` or lambda template whose value is needed | error: `apply didn't output to print` |
| `OUTPUT` in a procedure-text template | the template's output |
| `FOREACH` | a `.MACRO` (the manual calls it a library procedure) |

### Decisions (2026-12-08)

1. **Templates match UCBLogo:** `OUTPUT` in a `?` or lambda template
   outputs from the procedure that ran `APPLY`; if `APPLY`'s value was
   wanted, the template ends without a value (`apply didn't output to
   ...`). `STOP` ends the template only. Procedure-text templates are
   their own procedure.
2. **`STOP` inside `REPEAT` ends the procedure**, as UCBLogo's manual,
   LCSI/Terrapin/MIT Logo and the classic books have it; a deliberate
   departure from 6.2.5's "skip to the next round".
3. **`FOR FOREACH WHILE UNTIL DO.WHILE DO.UNTIL` are C primitives** with
   UCBLogo's behaviour (`STOP` in `FOREACH`'s template skips to the next
   item, `OUTPUT` outputs from the procedure), for speed. Done
   2026-12-09; `tests/loops.lg` matches 6.2.5 except error wording.

Also found and fixed: a procedure whose last instruction called an
operation without using its value (`to a1  b1  end`, `b1` outputs 3)
output that value, because the tail call reused the frame. UCBLogo (and
now X16 Logo) reports `You don't say what to do with 3  in a1`.

Other differences found by `ucb_compare.sh` are listed in NEXT.md.
