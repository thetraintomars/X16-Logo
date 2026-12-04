# tests

Golden-output tests run against the host build by `make test`.

- `name.lg` — Logo input fed to the interpreter on stdin
- `name.expected` — exact expected stdout

The hardware self-test is also run (2 MB and 512 KB bank configurations).
