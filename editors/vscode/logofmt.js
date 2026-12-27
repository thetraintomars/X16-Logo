// logofmt.js: format Logo programs the way the editor's F7 does.
//
// A JavaScript copy of tools/logofmt.py (itself a copy of
// lib/LOGOLIB/EDIT.F7.LG), rule for rule, for the VS Code extension;
// tools/check_logofmt.sh checks that all three give the same text. See
// logofmt.py for the rules, including the splitting of lines past 255
// characters, which F7 refuses. From the shell, like logofmt.py --stdout:
//
//   node logofmt.js FILE    print the formatted text (warnings to stderr)
'use strict';

const SPECIAL = new Set('| ;"\\()[]{}+-*/=<>');
const OPS = new Set('+-*/=<>');
const NUMBER = /^(\d+\.?\d*|\.\d+)([eE]\d+)?$/;
const KEYS_MAX = 255; // F7, F1 F8 F9 work on lines of up to this
const LOAD_MAX = 510; // LOAD and F2 read lines of up to this
const WRAP = 250; // a long line is split into lines of at most this

// [tidied text, brackets opened minus closed, ] or } before anything]
function scan(l, depth, ops) {
  let out = '';
  let net = 0, lead = 0;
  let front = true, bar = false, gap = false, q = false, cmt = false;
  const n = l.length;
  let i = 0;
  while (i < n) {
    const c = l[i];
    if (!bar && !SPECIAL.has(c)) {
      if (gap) {
        if (out) out += ' ';
        gap = false;
      }
      out += c;
      front = false;
    } else if (bar) {
      out += c;
      if (c === '|') bar = false;
    } else if (c === ' ') {
      gap = true;
      q = false;
    } else if (ops && !q && OPS.has(c) && depth + net < 1) {
      // an operator to space (EDIT.F7.OP)
      const p = out ? out[out.length - 1] : '';
      front = false;
      if (c === '-' && unary(out, gap, l, i, p)) {
        if (gap && out) out += ' ';
        gap = false;
        out += c;
      } else {
        if (out) out += ' ';
        out += c;
        if (i < n - 1) {
          const nx = l[i + 1];
          if ((c === '<' && (nx === '=' || nx === '>')) || (c === '>' && nx === '=')) {
            out += nx;
            i += 1;
          }
        }
        gap = true;
      }
    } else {
      if (gap && out) out += ' ';
      gap = false;
      if (c === ';') {
        cmt = true;
        out += l.slice(i);
        i = n;
      } else {
        out += c;
        if (c === '|') bar = true;
        if (c === '"') q = true;
        if ('()[]{}'.includes(c)) q = false;
        if (c === '\\' && i < n - 1) {
          i += 1;
          out += l[i];
        }
        if (c === '[' || c === '{') net += 1;
        if (c === ']' || c === '}') {
          net -= 1;
          if (front) lead += 1;
        } else {
          front = false;
        }
      }
    }
    i += 1;
  }
  if (!cmt && !bar && out.length > 1 && out[out.length - 1] === '~') {
    if (!' \\'.includes(out[out.length - 2])) out = out.slice(0, -1) + ' ~';
  }
  return [out, net, lead];
}

// is this minus sign one to leave as it is? (EDIT.F7.UNARY)
function unary(out, gap, l, i, p) {
  if (!out) return true;
  if (gap) {
    if (i === l.length - 1) return false;
    return l[i + 1] !== ' ';
  }
  if ('()[{+-*/=<>@'.includes(p)) return true;   // @: {a b}@-1
  if (p === 'e' || p === 'E') return NUMBER.test(tok(out) + '0');
  return false;
}

// the end of out after its last space or bracket (1e of 1e-5)
function tok(out) {
  let k = '';
  for (let j = out.length - 1; j >= 0; j--) {
    if ('()[]{} '.includes(out[j])) break;
    k = out[j] + k;
  }
  return k;
}

// t cut at the spaces it may be split at: [piece, in a comment]
function pieces(t) {
  const res = [];
  let cur = '';
  let bar = false, esc = false, cmt = false, pcmt = false;
  for (const c of t) {
    if (c === ' ' && !bar && !esc) {
      res.push([cur, pcmt]);
      cur = '';
      pcmt = cmt;
      continue;
    }
    cur += c;
    if (esc) esc = false;
    else if (c === '\\') esc = true;
    else if (c === '|') bar = !bar;
    else if (c === ';' && !bar) cmt = true;
  }
  res.push([cur, pcmt]);
  return res;
}

// how many ] or } the pieces ps start with, before anything else
function leadOf(ps) {
  let k = 0;
  for (const [piece] of ps) {
    for (const c of piece) {
      if (c !== ']' && c !== '}') return k;
      k++;
    }
  }
  return k;
}

// t (tidied, depth open before it) as lines of at most WRAP, each
// indented as F7 indents it: [lines, depth after]
function wrap(t, inProc, depth) {
  const out = [];
  let line = null;
  const ps = pieces(t);
  const indent = rest => ' '.repeat((inProc ? 2 : 0) + 2 * Math.max(0, depth - leadOf(rest)));
  for (let k = 0; k < ps.length; k++) {
    let [piece, pcmt] = ps[k];
    if (line === null) {
      line = indent(ps.slice(k)) + piece;
      continue;
    }
    const fits = line.length + 1 + piece.length + (pcmt ? 0 : 2) <= WRAP;
    if (fits || piece.length + 2 * depth + 4 > WRAP) {
      line += ' ' + piece; // (a piece too long for any line stays)
      continue;
    }
    if (pcmt) {
      out.push(line);
      piece = '; ' + piece;
    } else {
      out.push(line + ' ~');
    }
    depth = Math.max(0, depth + scan(out[out.length - 1].replace(/^ +/, ''), depth, false)[1]);
    line = indent([[piece, pcmt]].concat(ps.slice(k + 1))) + piece;
  }
  out.push(line);
  depth = Math.max(0, depth + scan(line.replace(/^ +/, ''), depth, false)[1]);
  return [out, depth];
}

// one entry per line of lines: the line formatted, or, for a line past
// KEYS_MAX, the lines it is split into, joined by newlines. warn, an
// array, gets [line number, length] for each still too long.
function formatLines(lines, warn) {
  let inProc = false;
  let depth = 0;
  const res = [];
  for (let num = 1; num <= lines.length; num++) {
    const l = lines[num - 1];
    const [t, net, lead] = scan(l, depth, true);
    if (!t) {
      res.push('');
      continue;
    }
    const w = 'tTeE.'.includes(t[0]) ? t.split(' ', 1)[0].toLowerCase() : '';
    if (w === 'to' || w === '.macro') {
      inProc = true;
      depth = 0;
      res.push(scan(l, depth, false)[0]);
      continue;
    }
    if (w === 'end') {
      inProc = false;
      depth = 0;
      res.push(t);
      continue;
    }
    const ind = (inProc ? 2 : 0) + 2 * Math.max(0, depth - lead);
    if (ind + t.length > KEYS_MAX) {
      const [split, after] = wrap(t, inProc, depth);
      depth = after;
      res.push(split.join('\n'));
      if (warn) for (const x of split) if (x.length > KEYS_MAX) warn.push([num, x.length]);
      continue;
    }
    depth = Math.max(0, depth + net);
    res.push(' '.repeat(ind) + t);
  }
  return res;
}

function formatText(text, warn) {
  const lines = text.split('\n');
  if (lines.length && lines[lines.length - 1] === '') lines.pop();
  return formatLines(lines, warn).join('\n') + '\n';
}

// a warning's words, as logofmt.py prints them
function warning([num, n]) {
  const why = n > LOAD_MAX ? 'LOAD and F2 refuse it' : "F7 and the editor's F1 F8 F9 refuse it";
  return `${num}: a line of ${n} characters with no space to split at: ${why}`;
}

module.exports = { formatLines, formatText, warning };

if (require.main === module) {
  const fs = require('fs');
  const path = process.argv[2];
  if (!path) {
    process.stderr.write('usage: node logofmt.js FILE\n');
    process.exit(2);
  }
  // latin1 both ways, as logofmt.py reads and writes: bytes kept as they are
  const warn = [];
  process.stdout.write(Buffer.from(formatText(fs.readFileSync(path, 'latin1'), warn), 'latin1'));
  for (const w of warn) process.stderr.write(`${path}:${warning(w)}\n`);
}
