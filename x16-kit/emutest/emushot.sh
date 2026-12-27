#!/usr/bin/env bash
# emushot.sh CARD PROGRAM.PRG TEST out.png
# Saves x16emu's screen at the end of a program as a PNG. Part of
# x16-kit (MIT licence; see README.md).
#
# Copies TEST onto a copy of the emulated SD card (the folder CARD) as
# TEST.IN, runs PROGRAM.PRG at normal speed while x16emu records a GIF
# that only takes the frames the program asks for (emutest_frame), and
# saves the last of them once the program prints @@END@@. Needs python3
# with Pillow. In warp mode (EMU_WARP=-warp) the emulator skips frames
# and may miss the capture.
#
# Settings: X16EMU=path, EMU_INPUT=NAME (default TEST.IN), EMU_TIMEOUT=S
# (default 150), KEEP=file.gif keeps the GIF too, PYTHON=path a Python
# with Pillow (default python3).
set -eu
if [ $# -ne 4 ]; then
    sed -n '2,3p' "$0" | sed 's/^# //' >&2
    exit 2
fi
CARD="$1"; PRG="$2"; TEST="$3"; OUT="$4"
X16EMU="${X16EMU:-x16emu}"
TIMEOUT="${EMU_TIMEOUT:-150}"
W=$(mktemp -d)
trap '[ -n "${KEEP:-}" ] && cp "$W/shot.gif" "$KEEP"; rm -rf "$W"' EXIT
cp -R "$CARD/." "$W/card"
cp "$PRG" "$W/card/"
cp "$TEST" "$W/card/${EMU_INPUT:-TEST.IN}"
"$X16EMU" -sound none -fsroot "$W/card" -prg "$W/card/$(basename "$PRG")" -run -echo iso \
    ${EMU_WARP-} -gif "$W/shot.gif,wait" > "$W/log" 2>&1 &
pid=$!
for _ in $(seq $((TIMEOUT * 4))); do
    grep -q "@@END@@" "$W/log" && break
    kill -0 $pid 2>/dev/null || break
    sleep 0.25
done
sleep 0.5
kill $pid 2>/dev/null || true
wait $pid 2>/dev/null || true
grep -q "@@END@@" "$W/log" || { echo "emushot: no @@END@@ after ${TIMEOUT}s" >&2; exit 1; }
"${PYTHON:-python3}" -c "
from PIL import Image; import sys
im = Image.open(sys.argv[1]); im.seek(im.n_frames - 1)
pal = im.getpalette(); idx = im.tobytes()
rgb = bytes(c for i in idx for c in pal[i * 3:i * 3 + 3])   # ignore GIF transparency
Image.frombytes('RGB', im.size, rgb).save(sys.argv[2])
" "$W/shot.gif" "$OUT"
echo "saved $OUT"
