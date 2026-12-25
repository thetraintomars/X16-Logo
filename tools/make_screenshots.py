#!/usr/bin/env python3
"""make_screenshots.py: the README's pictures, from the X16 emulator.

Makes assets/screenshots/:
  rotating-squares.png  36 squares turned 10 degrees apart (the README
                        shows SQUARES, below, beside it)
  turtle-square.gif     the turtle drawing a square, a step at a time
  editor.png            the 80x60 editor with examples/worm.lg

Each program runs in x16emu as STARTUP.LG next to the normal build
(build/x16, `make x16`), in a folder of its own, while the emulator
records its screen (-gif); the picture is the recording's last frame,
or for the GIF the frames where the turtle moves. Runs at normal speed
(warp mode skips frames), about a minute and a half in all, and opens
the emulator's window meanwhile. Needs python3 with Pillow.

  make screenshots                 (X16EMU from config.local.mk;
                                    PYTHON=... for one with Pillow)
  X16EMU=path/to/x16emu python3 tools/make_screenshots.py
"""
import os
import shutil
import subprocess
import sys
import tempfile
import time

try:
    from PIL import Image, ImageChops
except ImportError:
    sys.exit('make_screenshots.py: needs Pillow (pip install pillow; '
             'make screenshots PYTHON=a python that has it)')

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, 'build', 'x16')
OUT = os.path.join(ROOT, 'assets', 'screenshots')
X16EMU = os.environ.get('X16EMU', 'x16emu')

# shown in the README beside the picture: keep the two the same
SQUARES = """to square :size
  repeat 4 [fd :size rt 90]
end

cs ht fs
repeat 36 [
  setpc item 1 + remainder repcount 6 [2 8 7 5 14 4]
  square 80
  rt 10
]
"""

# FD 4 and RT 5 with a WAIT between, so the drawing can be seen; the
# waits before and after give the GIF still frames to start and end on
TURTLE = """cs fs setpc 7
pu setxy -50 -50 pd
wait 45
repeat 4 [
  repeat 25 [fd 4 wait 2]
  repeat 18 [rt 5 wait 2]
]
wait 90
"""

EDITOR = """load "worm.lg
hires
edit [worm.step steer turn place.food eat faster]
"""


def record(startup, seconds, extra=None):
    """the emulator's screen as a GIF while STARTUP.LG runs (a PIL image)"""
    w = tempfile.mkdtemp(prefix='x16shot')
    try:
        for f in ('LOGO.PRG', 'LOGO.BNK'):
            shutil.copy(os.path.join(BUILD, f), w)
        shutil.copytree(os.path.join(BUILD, 'LOGOLIB'), os.path.join(w, 'LOGOLIB'))
        for name, path in (extra or {}).items():
            shutil.copy(path, os.path.join(w, name))
        with open(os.path.join(w, 'STARTUP.LG'), 'w') as f:
            f.write(startup)
        gif = os.path.join(w, 'rec.gif')
        emu = subprocess.Popen([X16EMU, '-sound', 'none', '-fsroot', w,
                                '-prg', os.path.join(w, 'LOGO.PRG'), '-run',
                                '-gif', gif],
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        time.sleep(seconds)
        emu.terminate()
        emu.wait()
        im = Image.open(gif)
        im.load()
        frames = []
        for i in range(im.n_frames):
            im.seek(i)
            frames.append(im.convert('RGB'))
        return frames
    finally:
        shutil.rmtree(w)


def save_png(img, name):
    img.quantize(colors=16).save(os.path.join(OUT, name), optimize=True)
    print('saved assets/screenshots/' + name)


def squares():
    frames = record(SQUARES, 15)
    save_png(frames[-1].crop((80, 0, 560, 480)), 'rotating-squares.png')


def turtle():
    frames = record(TURTLE, 22)
    box = (150, 80, 470, 400)   # the square, centred, at the X16's 2x pixels
    crops = [f.crop(box) for f in frames]
    # from the frame before the turtle first moves to the last that changes
    moved = [i for i in range(1, len(crops))
             if ImageChops.difference(crops[i], crops[i - 1]).getbbox()]
    # before that, the start-up and the screen clearing; then the WAIT 45,
    # the last time nothing changes for a while until the drawing ends
    start = [moved[k] for k in range(1, len(moved)) if moved[k] - moved[k - 1] > 30][-1]
    end = moved[-1]
    # the turtle moves every other frame (WAIT 2)
    keep = crops[start - 1:end + 2:2]
    ref = keep[-1].quantize(colors=16)   # the last has every colour
    q = [f.quantize(palette=ref, dither=Image.Dither.NONE) for f in keep]
    durations = [33] * len(q)
    durations[0], durations[-1] = 700, 1800
    q[0].save(os.path.join(OUT, 'turtle-square.gif'), save_all=True,
              append_images=q[1:], duration=durations, loop=0,
              optimize=True, disposal=1)
    print('saved assets/screenshots/turtle-square.gif (%d frames)' % len(q))


def editor():
    frames = record(EDITOR, 25, {'WORM.LG': os.path.join(ROOT, 'examples', 'worm.lg')})
    save_png(frames[-1], 'editor.png')


def readme_matches():
    readme = open(os.path.join(ROOT, 'README.md')).read()
    return '```logo\n' + SQUARES + '```' in readme


def main():
    if not os.path.exists(os.path.join(BUILD, 'LOGO.PRG')):
        print('make_screenshots.py: no build/x16/LOGO.PRG: make x16 first')
        return 1
    if shutil.which(X16EMU) is None and not os.path.exists(X16EMU):
        print('make_screenshots.py: no emulator: set X16EMU')
        return 1
    os.makedirs(OUT, exist_ok=True)
    squares()
    turtle()
    editor()
    if not readme_matches():
        print('make_screenshots.py: the squares code in README.md differs from SQUARES')
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
