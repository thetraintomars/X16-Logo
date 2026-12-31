#!/usr/bin/env python3
"""make_edit_test.py — writes forth/tests/edit.fs: EDIT's test, whose
keys are raw X16 key codes between its lines (the test build's editor
reads them from TEST.IN), as X16 Logo's tools/make_edit_test.py does for
tests/edit.lg. Run it again after changing the test below."""
import os

DOWN, RETURN, F2, F7, F8, F9, F10, END = 0x11, 0x0D, 0x89, 0x88, 0x8C, 0x10, 0x15, 0x04
F1, RIGHT = 0x85, 0x1D

def keys(*ks):
    out = b""
    for k in ks:
        out += k.encode() if isinstance(k, str) else bytes([k])
    return out + b"\n"

t = b""
t += b"\\ edit.fs: EDIT over x16-kit/edit (made by make_edit_test.py: its keys\n"
t += b"\\ are raw key codes between the lines)\n"
t += b's" T1.FS" delete-file drop\n'
t += b"\\ a new file: typed, F2 saves it\n"
t += b"edit T1.FS\n" + keys(": sq dup * ;", RETURN, F2)
t += b's" T1.FS" included 7 sq . cr\n'
t += b"\\ again: a line more, then F8 saves, leaves and INCLUDEs it\n"
t += b"edit T1.FS\n" + keys(DOWN, ": cube dup sq * ;", RETURN, F8)
t += b"3 cube . cr\n"
t += b"\\ F1 on a word: HELP on it (the test's card has no help files, so it\n"
t += b"\\ says so), then a key goes back to the text; on an empty line, the keys\n"
t += b"edit T1.FS\n" + keys(*[RIGHT] * 5, F1, " ", END, RETURN, F1, " ", F10)
t += b".s cr\n"
t += b"\\ F10 leaves without saving; F7 says it has no use, and editing goes on\n"
t += b"edit T1.FS\n" + keys("junk", F7, "more junk", F10)
t += b's" T1.FS" included 2 cube . cr\n'
t += b"\\ a function key's word of one's own: the cursor's line, then done\n"
t += b": where edit-line . edit-file type edit-done ;  ' where is edit-f9\n"
t += b"edit T1.FS\n" + keys(DOWN, DOWN, END, F9)
t += b"cr\n"
t += b"\\ F9's own action again: save as a new name (asked for), then F10\n"
t += b"' (edit-saveas) is edit-f9\n"
t += b"edit T1.FS\n" + bytes([F9]) + b"T2.FS\n" + keys(F10)
t += b's" T2.FS" included 4 cube . cr\n'
t += b's" T2.FS" delete-file . cr\n'
t += b"\\ a name too long for EDIT-RENAME (248 characters at most)\n"
t += b": long edit-file drop 249 edit-rename ; ' long catch . cr\n"
t += b's" T1.FS" delete-file . cr\n'
here = os.path.dirname(os.path.abspath(__file__))
with open(os.path.join(here, "edit.fs"), "wb") as f:
    f.write(t)
