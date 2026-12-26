// logofmt.js: format Logo programs the way the editor's F7 does.
//
// A JavaScript copy of tools/logofmt.py (itself a copy of
// lib/LOGOLIB/EDIT.F7.LG), rule for rule, for the VS Code extension;
// tools/check_logofmt.sh checks that all three give the same text. See
// logofmt.py for the rules. From the shell, like logofmt.py --stdout:
//
//   node logofmt.js FILE    print the formatted text
'use strict';

const SPECIAL = new Set('| ;"\\()[]{}+-*/=<>');
const OPS = new Set('+-*/=<>');
const NUMBER = /^(\d+\.?\d*|\.\d+)([eE]\d+)?$/;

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

function formatLines(lines) {
  let inProc = false;
  let depth = 0;
  const res = [];
  for (const l of lines) {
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
    depth = Math.max(0, depth + net);
    res.push(' '.repeat(ind) + t);
  }
  return res;
}

function formatText(text) {
  const lines = text.split('\n');
  if (lines.length && lines[lines.length - 1] === '') lines.pop();
  return formatLines(lines).join('\n') + '\n';
}

module.exports = { formatLines, formatText };

if (require.main === module) {
  const fs = require('fs');
  const path = process.argv[2];
  if (!path) {
    process.stderr.write('usage: node logofmt.js FILE\n');
    process.exit(2);
  }
  // latin1 both ways, as logofmt.py reads and writes: bytes kept as they are
  process.stdout.write(Buffer.from(formatText(fs.readFileSync(path, 'latin1')), 'latin1'));
}
