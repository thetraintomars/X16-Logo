#!/usr/bin/env python3
"""fmpatches.py: FM instrument banks as patch files for X16 Logo.

  fmpatches.py BANK OUT.PAT [--drums] [--notice FILE] [--source TEXT]

Reads a bank of FM instruments and writes a patch file: one instrument
a line, which LOGOLIB's PATCHFILE and PATCHNAME read and SETINSTRUMENT
takes:

  setinstrument 17 patchfile "fmmidi.pat 40
  print patchname "fmmidi.pat 40

BANK is a WOPN file (libOPNMIDI's banks for the YM2612 and YM2608, made
with OPN2BankEditor; its first melodic bank, or with --drums its first
percussion bank) or an OPM file (VOPM's text format for the YM2151, as
Furnace and other trackers export). The OPN chips' operators have the
YM2151's registers bit for bit (detune and multiple, total level, key
scaling and attack, decay 1, decay 2, sustain level and release) and in
the same order, so they copy across; what the YM2151 lacks, the YM2612's
SSG-EG envelope shapes, is left out (the count is printed). The
envelopes run about 5% slower than on a YM2612 (the chips' clocks).

A line is LINE characters: the 26 numbers of the ROM's patch format,
each in 4 columns ($20 RL/FB/CON, $38 PMS/AMS, then registers $40-$F8
of the operators M1 M2 C1 C2), then the name, padded with spaces. Line
n (from 0) is instrument n: MIDI program n, or with --drums MIDI note n.
After the last come comment lines: where the bank came from, and its
licence (--notice FILE copies FILE in, --source TEXT names the source).
Banks have licences of their own: keep the notice with the file, and
check the licence before sharing one (docs/THIRD_PARTY.md).

An instrument the bank leaves unnamed gets General MIDI's name for its
program or drum. A WOPN instrument meant to sound higher or lower than its notes (its
note offset) has that many semitones at the end of its name, "+12";
a drum, the note it is played at, "key 36". Neither is in the patch.
"""
import argparse
import re
import sys

LINE = 137          # 26 numbers of 4 columns, 32 of name, a new line
NAME = LINE - 1 - 26 * 4


# General MIDI's names, for instruments a bank leaves unnamed
GM = """Acoustic Grand Piano|Bright Acoustic Piano|Electric Grand Piano|Honky-tonk Piano|
Electric Piano 1|Electric Piano 2|Harpsichord|Clavinet|Celesta|Glockenspiel|Music Box|
Vibraphone|Marimba|Xylophone|Tubular Bells|Dulcimer|Drawbar Organ|Percussive Organ|
Rock Organ|Church Organ|Reed Organ|Accordion|Harmonica|Tango Accordion|
Acoustic Guitar nylon|Acoustic Guitar steel|Electric Guitar jazz|Electric Guitar clean|
Electric Guitar muted|Overdriven Guitar|Distortion Guitar|Guitar Harmonics|
Acoustic Bass|Electric Bass finger|Electric Bass pick|Fretless Bass|Slap Bass 1|
Slap Bass 2|Synth Bass 1|Synth Bass 2|Violin|Viola|Cello|Contrabass|Tremolo Strings|
Pizzicato Strings|Orchestral Harp|Timpani|String Ensemble 1|String Ensemble 2|
Synth Strings 1|Synth Strings 2|Choir Aahs|Voice Oohs|Synth Voice|Orchestra Hit|
Trumpet|Trombone|Tuba|Muted Trumpet|French Horn|Brass Section|Synth Brass 1|
Synth Brass 2|Soprano Sax|Alto Sax|Tenor Sax|Baritone Sax|Oboe|English Horn|Bassoon|
Clarinet|Piccolo|Flute|Recorder|Pan Flute|Blown Bottle|Shakuhachi|Whistle|Ocarina|
Lead 1 square|Lead 2 sawtooth|Lead 3 calliope|Lead 4 chiff|Lead 5 charang|
Lead 6 voice|Lead 7 fifths|Lead 8 bass + lead|Pad 1 new age|Pad 2 warm|
Pad 3 polysynth|Pad 4 choir|Pad 5 bowed|Pad 6 metallic|Pad 7 halo|Pad 8 sweep|
FX 1 rain|FX 2 soundtrack|FX 3 crystal|FX 4 atmosphere|FX 5 brightness|FX 6 goblins|
FX 7 echoes|FX 8 sci-fi|Sitar|Banjo|Shamisen|Koto|Kalimba|Bagpipe|Fiddle|Shanai|
Tinkle Bell|Agogo|Steel Drums|Woodblock|Taiko Drum|Melodic Tom|Synth Drum|
Reverse Cymbal|Guitar Fret Noise|Breath Noise|Seashore|Bird Tweet|Telephone Ring|
Helicopter|Applause|Gunshot""".replace('\n', '').split('|')
GM_DRUMS = dict(enumerate("""Acoustic Bass Drum|Bass Drum 1|Side Stick|Acoustic Snare|
Hand Clap|Electric Snare|Low Floor Tom|Closed Hi-Hat|High Floor Tom|Pedal Hi-Hat|
Low Tom|Open Hi-Hat|Low-Mid Tom|Hi-Mid Tom|Crash Cymbal 1|High Tom|Ride Cymbal 1|
Chinese Cymbal|Ride Bell|Tambourine|Splash Cymbal|Cowbell|Crash Cymbal 2|Vibraslap|
Ride Cymbal 2|Hi Bongo|Low Bongo|Mute Hi Conga|Open Hi Conga|Low Conga|High Timbale|
Low Timbale|High Agogo|Low Agogo|Cabasa|Maracas|Short Whistle|Long Whistle|
Short Guiro|Long Guiro|Claves|Hi Wood Block|Low Wood Block|Mute Cuica|Open Cuica|
Mute Triangle|Open Triangle""".replace('\n', '').split('|'), 35))
assert len(GM) == 128 and max(GM_DRUMS) == 81


def wopn(data, drums):
    """[(name, 26 bytes, ssg-eg used)] from a WOPN bank"""
    if data[:11] == b'WOPN2-BANK\0':
        version, p = 1, 11
    elif data[:11] == b'WOPN2-B2NK\0':
        version, p = int.from_bytes(data[11:13], 'little'), 13
    else:
        sys.exit('fmpatches.py: not a WOPN bank')
    melodic = int.from_bytes(data[p:p + 2], 'big')
    percussion = int.from_bytes(data[p + 2:p + 4], 'big')
    p += 5
    if version >= 2:
        p += 34 * (melodic + percussion)   # bank names, MIDI bank numbers
    size = 69 if version >= 2 else 65
    if drums:
        if not percussion:
            sys.exit('fmpatches.py: the bank has no drums')
        p += melodic * 128 * size
    out = []
    for k in range(128):
        ins = data[p + k * size:p + (k + 1) * size]
        name = ins[:32].split(b'\0')[0].decode('latin-1').strip()
        if not name:
            name = GM_DRUMS.get(k, 'drum %d' % k) if drums else GM[k]
        offset = int.from_bytes(ins[32:34], 'big', signed=True)
        key = ins[34]
        regs = [0xC0 | (ins[35] & 0x3F),                  # RL both, FB, CON
                ((ins[36] & 7) << 4) | ((ins[36] >> 4) & 3)]   # PMS, AMS
        ops = [ins[37 + op * 7:44 + op * 7] for op in range(4)]
        # $30 $40 $50 $60 $70 $80 (and $90, SSG-EG) per operator, as
        # the YM2151's $40 $60 $80 $A0 $C0 $E0, in register order
        for r in range(6):
            mask = (0x7F, 0x7F, 0xDF, 0x9F, 0x1F, 0xFF)[r]
            regs += [o[r] & mask for o in ops]
        ssg = any(o[6] & 8 for o in ops)
        blank = version >= 2 and ins[65:69] == b'\0\0\0\0'
        if blank or not any(regs[2:]):
            name, regs = 'empty', [0xC0, 0] + [0] * 4 + [0x7F] * 4 + [0] * 12 + [0xFF] * 4
        elif drums:
            name += ' key %d' % key
        elif offset:
            name += ' %+d' % offset
        out.append((name, regs, ssg))
    return out


def opm(text):
    """[(name, 26 bytes, False)] from an OPM (VOPM) file"""
    out = []
    cur = None
    for line in text.splitlines():
        line = line.split('//')[0].strip()
        m = re.match(r'@:\s*(\d+)\s*(.*)', line)
        if m:
            cur = {'name': m.group(2).strip()}
            out.append(cur)
            continue
        m = re.match(r'(CH|M1|C1|M2|C2):(.*)', line)
        if m and cur is not None:
            cur[m.group(1)] = [int(x) for x in m.group(2).split()]
    res = []
    for ins in out:
        if not all(k in ins for k in ('CH', 'M1', 'C1', 'M2', 'C2')):
            continue
        _, fl, con, ams, pms = ins['CH'][:5]
        regs = [0xC0 | (fl & 7) << 3 | (con & 7), (pms & 7) << 4 | (ams & 3)]
        ops = [ins[k] for k in ('M1', 'M2', 'C1', 'C2')]   # register order
        # each: AR D1R D2R RR D1L TL KS MUL DT1 DT2 AMS-EN
        regs += [(o[8] & 7) << 4 | (o[7] & 15) for o in ops]            # $40
        regs += [o[5] & 0x7F for o in ops]                              # $60
        regs += [(o[6] & 3) << 6 | (o[0] & 31) for o in ops]            # $80
        regs += [(0x80 if o[10] else 0) | (o[1] & 31) for o in ops]     # $A0
        regs += [(o[9] & 3) << 6 | (o[2] & 31) for o in ops]            # $C0
        regs += [(o[4] & 15) << 4 | (o[3] & 15) for o in ops]           # $E0
        res.append((ins['name'], regs, False))
    return res


def clean(name):
    """a name READLIST reads back as words: letters, digits and - . + ' # &"""
    name = re.sub(r"[^A-Za-z0-9 .+'#&-]", ' ', name)
    return ' '.join(name.split())[:NAME] or 'unnamed'


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    ap.add_argument('bank')
    ap.add_argument('out')
    ap.add_argument('--drums', action='store_true',
                    help="a WOPN bank's drums, by MIDI note")
    ap.add_argument('--notice', help='a file to copy in as comments (the licence)')
    ap.add_argument('--source', help='where the bank came from')
    a = ap.parse_args()
    data = open(a.bank, 'rb').read()
    if data.startswith(b'WOPN2'):
        ins = wopn(data, a.drums)
    else:
        ins = opm(data.decode('latin-1'))
    if not ins:
        sys.exit('fmpatches.py: no instruments found')
    lines = []
    for name, regs, _ in ins:
        line = ''.join('%4d' % b for b in regs)[1:] + ' ' + clean(name).ljust(NAME)
        assert len(line) == LINE - 1
        lines.append(line)
    notes = ['; %s: %d instrument(s) for X16 Logo (PATCHFILE, PATCHNAME), made by'
             % (a.out.split('/')[-1], len(ins)),
             '; tools/fmpatches.py from %s%s.' % (a.bank.split('/')[-1],
                                                ' (drums)' if a.drums else '')]
    if a.source:
        notes.append('; Source: ' + a.source)
    if a.notice:
        notes.append(';')
        notes += [('; ' + l).rstrip() for l in open(a.notice, encoding='latin-1').read().splitlines()]
    with open(a.out, 'w', encoding='latin-1', newline='\n') as f:
        f.write('\n'.join(lines + notes) + '\n')
    ssg = sum(1 for _, _, s in ins if s)
    print('%s: %d instrument%s%s' % (a.out, len(ins), '' if len(ins) == 1 else 's',
          ', %d use SSG-EG, which the YM2151 lacks' % ssg if ssg else ''))


if __name__ == '__main__':
    main()
