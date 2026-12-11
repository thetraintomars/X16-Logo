# External settings

Settings for tools outside this project that make working on it easier.

## Karabiner-Elements: PC Home/End keys and x16emu

`karabiner-home-end.txt` is a Karabiner-Elements rule that makes a PC
keyboard's Home and End keys behave as on a PC (one key press) in Mac
applications, by sending Cmd+Left / Cmd+Right. x16emu then receives
Cmd+arrows instead of Home and End, so the X16's Home/End (code $13 and
$04) never arrive.

`karabiner-home-end-x16emu.txt` is the same rule with x16emu left out:
each "frontmost_application_unless" condition also has
`"file_paths": ["/x16emu$"]` (x16emu is a plain program, not an app
bundle, so it is matched by its path, wherever it is installed). In
x16emu the keys then reach the X16 as Home and End.

To install it: Karabiner-Elements > Complex Modifications > Add your own
rule, paste the file's contents, save, and turn off the old rule. To
check the path matches: Karabiner-EventViewer > Frontmost Application,
with the x16emu window in front.

Without the rule, Ctrl+A / Ctrl+E do the same in X16 Logo's editor and
at its prompt.
