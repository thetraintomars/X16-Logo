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

Other differences found by `ucb_compare.sh` are listed in NEXT.md.
