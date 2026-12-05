# src/services

Language-neutral native services (PLAN §4): the turtle engine now; later
line/fill/dither, the sound queue, sprite motion, events and tiles.

Rule: services take and return plain integers, fixed-point values and
byte buffers — never Logo objects (`obj`) — and never call the evaluator
or allocate heap nodes. Logo primitives in `src/prims/` are thin wrappers,
so a future Forth (PLAN §11) can use the same services.
