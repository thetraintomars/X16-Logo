#!/usr/bin/env bash
# record_demo.sh: record a demo in x16emu as a video, one demo a video.
#
#   tools/record_demo.sh demos/snow.lg [PROC] record, then make the video
#   tools/record_demo.sh --encode snow [S]    only make the video again,
#                                             from S seconds in (default 0)
#
# Opens an emulator of its own (any other x16emu window is left alone)
# and records its screen (-gif) and sound (-wav) from power-on: the boot
# is part of the video. Its SD card is a temporary folder with LOGO.PRG,
# LOGO.BNK, LOGOLIB, demos/ and a STARTUP.LG that loads the demo and runs
# it: PROC, else the procedure the demo's second line names after
# "then" (snow.lg: "LOAD "demos/snow.lg, then SNOW"). Not build/x16, where
# a STARTUP.LG would be your own startup.lg (the Mac's disk ignores
# case). Close the emulator window when the demo is over: the recording
# ends with it. Then ffmpeg makes
#
#   build/video/NAME-1440p.mp4   the X16's 640x480, each pixel a sharp
#                                3x3 block (1920x1440: YouTube gives
#                                1440p far more bitrate than 480p)
#
# and keeps build/video/NAME.gif and NAME.wav, the emulator's own
# recordings, so the video can be made again (--encode) without
# recording again, from later on with S.
#
# Timing: a GIF frame can only last whole hundredths of a second, so
# x16emu marks each one 1/50 s. The emulator really draws 59.52 frames a
# second (VERA at 25 MHz: 25000000 / (800 * 525) = 1250/21), so the
# frames are retimed to that, which keeps them in step with the sound
# (the WAV has the emulator's own time: 48828 Hz, VERA's PSG rate).
set -euo pipefail
cd "$(dirname "$0")/.."

FPS=1250/21
OUT=build/video
X16_DIR=build/x16
FFMPEG=${FFMPEG:-$(command -v ffmpeg || echo /opt/homebrew/bin/ffmpeg)}

usage() {
    sed -n '4,6p' "$0" | sed 's/^# //' >&2
    exit 2
}

encode() {   # name, start in seconds
    local name=$1 start=$2
    local gif=$OUT/$name.gif wav=$OUT/$name.wav mp4=$OUT/$name-1440p.mp4
    [ -s "$gif" ] && [ -s "$wav" ] || { echo "record_demo: no $gif and $wav to encode" >&2; exit 1; }
    "$FFMPEG" -hide_banner -loglevel warning -stats -y \
        -i "$gif" -ss "$start" -ch_layout stereo -i "$wav" \
        -map 0:v -map 1:a \
        -vf "setpts=N/(($FPS)*TB),trim=start=$start,setpts=PTS-STARTPTS,scale=1920:1440:flags=neighbor" \
        -r "$FPS" -c:v libx264 -crf 16 -preset slow -pix_fmt yuv420p \
        -c:a aac -b:a 192k -ar 48000 -shortest -movflags +faststart "$mp4"
    echo "saved $mp4"
}

if [ "${1:-}" = "--encode" ]; then
    [ $# -ge 2 ] || usage
    encode "$2" "${3:-0}"
    exit 0
fi
[ $# -ge 1 ] && [ $# -le 2 ] && [ -f "$1" ] || usage

demo=$1
name=$(basename "$demo" .lg)
proc=${2:-$(sed -n '2s/.*[Tt]hen \([A-Za-z0-9.]*[A-Za-z0-9]\).*/\1/p' "$demo")}
[ -n "$proc" ] || { echo "record_demo: $demo's second line names no procedure: give it after the file" >&2; exit 1; }
proc=$(echo "$proc" | tr 'A-Z' 'a-z')
[ -x "$FFMPEG" ] || { echo "record_demo: ffmpeg not found (brew install ffmpeg)" >&2; exit 1; }

# the emulator: X16EMU, else config.local.mk's, else x16emu on the PATH
if [ -z "${X16EMU:-}" ] && [ -f config.local.mk ]; then
    X16EMU=$(sed -n 's/^X16EMU *:*= *//p' config.local.mk | head -1)
    X16EMU=${X16EMU//\$(HOME)/$HOME}
fi
X16EMU=${X16EMU:-x16emu}

make -s --no-print-directory "$X16_DIR/LOGO.PRG" "$X16_DIR/LOGO.BNK" lib/LOGOLIB/INDEX.TXT
sd=$(mktemp -d "${TMPDIR:-/tmp}/x16demo.XXXXXX")
trap 'rm -rf "$sd"' EXIT
cp "$X16_DIR/LOGO.PRG" "$X16_DIR/LOGO.BNK" "$sd/"
mkdir -p "$sd/LOGOLIB" "$sd/demos"
cp lib/LOGOLIB/* "$sd/LOGOLIB/"
cp demos/*.lg "$sd/demos/"
printf 'load "demos/%s\n%s\n' "$name.lg" "$proc" > "$sd/STARTUP.LG"
mkdir -p "$OUT"
rm -f "$OUT/$name.gif" "$OUT/$name.wav"

echo "Recording $demo from power-on: STARTUP.LG loads it and runs ${proc}."
echo "Close the emulator window when the demo is over: that ends the recording."

"$X16EMU" -fsroot "$sd" -prg "$sd/LOGO.PRG" -run -scale 2 \
    -gif "$OUT/$name.gif" -wav "$OUT/$name.wav" >/dev/null 2>&1 || true

encode "$name" 0
