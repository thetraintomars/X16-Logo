# LOGOLIB

The Logo library: one file per procedure, `NAME.LG`, loaded the first
time a program uses `NAME` ("I don't know how to NAME" triggers the
load, as in UCBLogo). A file may define helper procedures too, but may
contain only `TO ... END` definitions and comments. Everything loaded is
buried (hidden from listings). On the X16 this folder sits next to
LOGO.PRG; the build copies it there.
