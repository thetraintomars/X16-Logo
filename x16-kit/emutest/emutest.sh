#!/usr/bin/env bash
# emutest.sh CARD PROGRAM.PRG TEST...
# Golden-output tests in x16emu. Part of x16-kit (MIT licence; see
# README.md).
#
# For each TEST file: copies it onto the emulated SD card (the folder
# CARD) as TEST.IN, runs PROGRAM.PRG at full speed, takes what the
# program printed between its @@BEGIN@@ and @@END@@ lines (emutest.h),
# leaving out marker lines (any line that starts and ends with @@), and
# compares it with TEST's .expected file (the same name, the extension
# changed), printing the differences. Exits 0 only if every test passed.
#
# Settings (environment variables):
#   X16EMU=path        the emulator (default: x16emu on the PATH)
#   EMU_INPUT=NAME     the name a test is copied as (default TEST.IN)
#   EMU_RAM=KB         banked RAM, 8 to 2048 (default 2048)
#   EMU_TIMEOUT=S      seconds a test may take (default 180)
#   EMU_CART=file.crt  boot this cartridge instead of PROGRAM.PRG
#                      (give PROGRAM.PRG as "-")
#   EMU_PREPARE=prog   run as `prog TEST CARD` before each test, to put
#                      files it needs on the card; if it exits with 3,
#                      the test is skipped and what it printed says why;
#                      any other failure fails the test. Run once more
#                      as `prog --done CARD` at the end, to tidy up.
#                      A program's path, not a command line: it may
#                      contain spaces.
#   HW_MAX=N           fail a test whose program used more than N bytes
#                      of the 6502 stack (default 200; the rest is for
#                      interrupts)
#   C_SPARE=N          fail a test that left less than N bytes of the C
#                      stack unused (default 256)
#   EMU_TAIL=N         lines of the screen to show when a test hangs
#                      (default 5)
#   EMU_SDCARD=img     run on an SD card image instead of the CARD
#                      folder: for each test a fresh copy of img (a FAT32
#                      image, or a .zip holding one, as x16emu's
#                      sdcard.img.zip), CARD's files copied onto it, so
#                      the ROM's own DOS serves them, not x16emu's
#                      -fsroot stand-in (which takes names of only 79
#                      characters in all, where the DOS takes 255).
#                      Copies with mtools (mcopy) if it is there, else
#                      with macOS's hdiutil and mount.
# The stack limits apply only to a program that prints @@STACK@@
# (emutest_report).
set -u
if [ $# -lt 3 ]; then
    sed -n '2,3p' "$0" | sed 's/^# //' >&2
    exit 2
fi
CARD="$1"
PRG="$2"
shift 2
X16EMU="${X16EMU:-x16emu}"
INPUT="${EMU_INPUT:-TEST.IN}"
RAM="${EMU_RAM:-2048}"
TIMEOUT="${EMU_TIMEOUT:-180}"
HW_MAX="${HW_MAX:-200}"
C_SPARE="${C_SPARE:-256}"
if [ -n "${EMU_CART:-}" ]; then
    START=(-cart "$EMU_CART")
else
    START=(-prg "$PRG" -run)
fi
pass=0
fail=0
skip=0

# EMU_SDCARD: CARD's files onto a fresh copy of the image, as file $1
sd_card() {
    if [[ "$EMU_SDCARD" == *.zip ]]; then
        unzip -p "$EMU_SDCARD" '*.img' >"$1"
    else
        cp "$EMU_SDCARD" "$1"
    fi
    if command -v mcopy >/dev/null; then
        # the first partition's start, from the partition table
        local lba
        lba=$(od -An -t u4 -j 454 -N 4 "$1" | tr -d ' ')
        mcopy -s -o -i "$1@@$((lba * 512))" "$CARD"/* ::/
    else
        local dev mnt
        dev=$(hdiutil attach -nomount -imagekey diskimage-class=CRawDiskImage "$1" |
              awk '/FAT_32/ {print $1}')
        mnt=$(mktemp -d)
        mount -t msdos "$dev" "$mnt" && cp -R "$CARD"/. "$mnt"/
        umount "$mnt"
        hdiutil detach "${dev%s[0-9]*}" >/dev/null
        rmdir "$mnt"
    fi
}

for t in "$@"; do
    if [ -n "${EMU_PREPARE:-}" ]; then
        why=$("$EMU_PREPARE" "$t" "$CARD")
        st=$?
        if [ $st -eq 3 ]; then
            echo "skip  $t${why:+ ($why)}"
            skip=$((skip + 1))
            continue
        elif [ $st -ne 0 ]; then
            echo "FAIL  $t (EMU_PREPARE failed${why:+: $why})"
            fail=$((fail + 1))
            continue
        fi
    fi
    exp="${t%.*}.expected"
    cp "$t" "$CARD/$INPUT"
    log=$(mktemp)
    start=$(date +%s)
    if [ -n "${EMU_SDCARD:-}" ]; then
        img=$(mktemp)
        sd_card "$img"
        DRIVE=(-sdcard "$img")
    else
        img=""
        DRIVE=(-fsroot "$CARD")
    fi
    "$X16EMU" -sound none "${DRIVE[@]}" "${START[@]}" -echo iso -warp -ram "$RAM" \
        >"$log" 2>&1 &
    pid=$!
    for _ in $(seq $((TIMEOUT * 4))); do
        grep -q "@@END@@" "$log" && break
        kill -0 "$pid" 2>/dev/null || break
        sleep 0.25
    done
    kill "$pid" 2>/dev/null
    wait "$pid" 2>/dev/null
    secs=$(( $(date +%s) - start ))

    lines=$(tr '\r' '\n' <"$log")
    got=$(sed -n '/@@BEGIN@@/,/@@END@@/p' <<<"$lines" | sed '1d;$d' | grep -v '^@@.*@@$')
    # the deepest stack use (emutest_report): "used OF room HW hw"
    read -r used room hw <<<"$(sed -n 's/^@@STACK \([0-9]*\) OF \([0-9]*\) HW \([0-9]*\)@@$/\1 \2 \3/p' <<<"$lines")"
    stk=""
    [ -n "${used:-}" ] && stk=", C stack $used of $room, 6502 stack $hw of 256"
    if ! grep -q "@@END@@" "$log"; then
        echo "FAIL  $t (no @@END@@ after ${secs}s)"
        tail -"${EMU_TAIL:-5}" <<<"$lines" | sed 's/^/      /'
        fail=$((fail + 1))
    elif [ -n "${used:-}" ] && { [ "$hw" -gt "$HW_MAX" ] || [ $((room - used)) -lt "$C_SPARE" ]; }; then
        echo "FAIL  $t (stack too deep$stk: limits 6502 $HW_MAX, C spare $C_SPARE)"
        fail=$((fail + 1))
    elif [ ! -f "$exp" ]; then
        echo "FAIL  $t (no $exp)"
        fail=$((fail + 1))
    elif diff -u "$exp" <(printf '%s\n' "$got") >"$log.diff"; then
        echo "ok    $t (${secs}s, ${RAM} KB$stk)"
        pass=$((pass + 1))
    else
        echo "FAIL  $t"
        sed 's/^/      /' "$log.diff"
        fail=$((fail + 1))
    fi
    rm -f "$log" "$log.diff" ${img:+"$img"}
done
[ -n "${EMU_PREPARE:-}" ] && "$EMU_PREPARE" --done "$CARD" >/dev/null
rm -f "$CARD/$INPUT"

[ "$skip" -gt 0 ] && skipped=", $skip skipped" || skipped=""
echo "emulator: $pass passed, $fail failed$skipped"
[ "$fail" -eq 0 ]
