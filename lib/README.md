# lib

Logo procedures written in Logo itself (`MAP`, `FILTER`, `REDUCE`,
`FOREACH`, `FOR`, …). Arrives in Step 5 (see [docs/NEXT.md](../docs/NEXT.md)):
a small core is loaded at start-up, the rest is autoloaded from
`LOGOLIB/` on the SD card the first time a procedure is used, and
programs can `LOAD` what they need.
