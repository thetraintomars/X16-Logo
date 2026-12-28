/* input.h — the mouse and the joysticks for the Commander X16. The mouse
   is sampled once a frame by a 60 Hz task (x16-kit/vsync), so a press
   between two looks isn't lost; the joysticks are the KERNAL's (its own
   interrupt reads the controllers). Part of x16-kit (MIT licence; see
   README.md). Settings: input_place.h. On a PC, input_host.c stands in:
   a mouse and joysticks the program sets, for its tests. */
#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include <stdint.h>

#include "input_place.h"

/* The mouse: x, y its pointer's pixel (0 .. cols * 8 - 1, rows * 8 -
   1); buttons held now (bit 0 left, 1 right, 2 middle); click the
   button of the last press (1 left, 2 right, 3 middle; 0 none), and cx,
   cy where it was (where the pointer started, before any). */
struct mouse_state {
    int16_t x, y;
    uint8_t buttons, click;
    int16_t cx, cy;
};

/* In INPUT_BANK if it is defined (mouse_on and mouse_off in
   INPUT_ON_BANK if that is): call these from there (or through a FAR
   wrapper).
   mouse_on: the KERNAL's pointer (sprite 0) shown over a screen of cols
     x rows 8-pixel cells (40 x 30 for 320x240, 80 x 60 for 640x480;
     it starts in the middle), the 60 Hz task sampling it, and one
     sample now. Again when on: only the range changes (a new screen
     mode). mouse_off: the pointer hidden, the sampling stopped.
   mouse_read: the mouse as last sampled; the press taken (click back
     to 0) if take_click. Presses are noticed between reads, however far
     apart.
   joy_read: joystick n (0 the keyboard, by the KERNAL's mapping; 1-4
     SNES-style controllers): false if none is connected; else *held has
     a bit for each button held: bit 0 right, 1 left, 2 down, 3 up, 4
     start, 5 select, 6 Y, 7 B, 8 R, 9 L, 10 X, 11 A (the KERNAL's order,
     made active-high). */
void mouse_on(uint8_t cols, uint8_t rows);
void mouse_off(void);
void mouse_read(struct mouse_state *m, bool take_click);
bool joy_read(uint8_t n, uint16_t *held);
#define JOY_RIGHT 0x001
#define JOY_LEFT 0x002
#define JOY_DOWN 0x004
#define JOY_UP 0x008
#define JOY_START 0x010
#define JOY_SELECT 0x020
#define JOY_Y 0x040
#define JOY_B 0x080
#define JOY_R 0x100
#define JOY_L 0x200
#define JOY_X 0x400
#define JOY_A 0x800

/* ms_on: 1 while the mouse is on; ms_clicks: presses so far (for a
   program's own events: Logo's WHEN [click]) */
extern volatile uint8_t ms_on, ms_clicks;

/* the 60 Hz task (input_task.S), for the program's vs_tasks and
   vs_tasks_reset: one frame (nothing until mouse_on); no press kept.
   Each uses A and X, and keeps Y. */
void mouse_task(void);
void mouse_task_reset(void);

#if !defined(__mos__)
/* input_host.c: the mouse as the program sets it (a press of buttons'
   first, there, if any held), and joystick n connected with held (or
   not, held 0xFFFF); its press isn't counted in ms_clicks */
void input_host_mouse(int16_t x, int16_t y, uint8_t buttons);
void input_host_joy(uint8_t n, uint16_t held);
#endif

#endif
