\ input.fs: the mouse and joysticks, over x16-kit/input. Nobody is at
\ them in the tests: the pointer where it starts (the middle of the
\ 640x480 text screen), nothing pressed, no joystick connected (the
\ keyboard's, 0, counts once a key is used)
mousepos swap . . clickpos swap . . button? . button . cr
\ 320x240: the pointer's range follows the screen
lores mousepos 240 < . 320 < . cr
textscreen
0 joystick? . 1 joystick? . 0 joystick . 4 joystick . cr
\ the buttons' bits as constants (x16-kit/input's JOY_*), compiled too
joy-right . joy-left . joy-down . joy-up . joy-start . joy-select . cr
joy-y . joy-b . joy-r . joy-l . joy-x . joy-a . cr
: fire? ( buttons -- flag ) joy-a joy-b or and 0<> ; joy-a fire? . joy-up fire? . cr
5 joystick
