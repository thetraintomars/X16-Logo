# src/prims

Logo primitives, grouped by area (arithmetic, data, control, variables,
turtle, sound, files, editor). On the X16 each group runs from a code bank
(`#pragma clang section`, see `src/core/bank.h`) and is called through
`prim_call`. See [docs/PLAN.md](../../docs/PLAN.md).
