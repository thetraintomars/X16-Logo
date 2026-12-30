#!/usr/bin/env python3
"""make_more_test.py — writes forth/tests/more.fs: MORE's test, whose
keys at each "-- more --" follow the line that asks (the test build's
console reads them from TEST.IN: console_config.h), as X16 Logo's
tools/make_more_test.py does for tests/more.lg. Space is a page more,
Return a line more, q stops. The test build's echo shows everything
printed, paged or not, so the output shows where q stopped it, and a
question where none should be would eat the next line. Pages are 59
rows (the 80 x 60 text screen). Run it again after changing the test."""
import os

t = b""
t += b"\\ more.fs: MORE (made by make_more_test.py: the keys answered at\n"
t += b"\\ -- more -- come after the lines)\n"
t += b": lines ( n -- ) 0 do i . cr loop ;\n"
t += b"\\ a page (59 rows), Space; 59 more, Return: one more; Space\n"
t += b"more 130 lines\n" + b" \r " + b"\n"
t += b".( after) cr\n"
t += b"\\ q stops it, as the STOP key does\n"
t += b"more 200 lines\n" + b"q" + b"\n"
t += b".( back) cr\n"
t += b"\\ paging ends at the next line: no question\n"
t += b"100 lines\n"
t += b".( done) cr\n"
here = os.path.dirname(os.path.abspath(__file__))
with open(os.path.join(here, "more.fs"), "wb") as f:
    f.write(t)
