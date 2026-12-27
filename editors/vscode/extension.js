// extension.js: X16 Logo's formatter for VS Code: Format Document,
// Format Selection and format on save, with the F7 rules (logofmt.js).
// A line past 255 characters, which F7 refuses, is split into several,
// and one that can't be split is named in a warning.
'use strict';

const vscode = require('vscode');
const { formatLines, warning } = require('./logofmt');

// edits for the lines from..to (0-based, inclusive) that F7 would change.
// The whole document is formatted either way: a line's indent depends on
// the TO and the open brackets above it.
function edits(doc, from, to) {
  const lines = [];
  for (let i = 0; i < doc.lineCount; i++) lines.push(doc.lineAt(i).text);
  const warn = [];
  const tidy = formatLines(lines, warn);
  const eol = doc.eol === vscode.EndOfLine.CRLF ? '\r\n' : '\n';
  const out = [];
  for (let i = from; i <= to; i++) {
    // a split line comes back as several, joined by \n
    if (tidy[i] !== lines[i]) out.push(vscode.TextEdit.replace(doc.lineAt(i).range, tidy[i].split('\n').join(eol)));
  }
  const shown = warn.filter(([num]) => num - 1 >= from && num - 1 <= to);
  if (shown.length) vscode.window.showWarningMessage('X16 Logo: line ' + warning(shown[0]) + (shown.length > 1 ? ` (and ${shown.length - 1} more)` : ''));
  // F7 ends the text with a new line
  const last = doc.lineAt(doc.lineCount - 1);
  if (to === doc.lineCount - 1 && !last.isEmptyOrWhitespace) {
    out.push(vscode.TextEdit.insert(last.range.end, eol));
  }
  return out;
}

function activate(context) {
  const selector = { language: 'x16logo' };
  context.subscriptions.push(
    vscode.languages.registerDocumentFormattingEditProvider(selector, {
      provideDocumentFormattingEdits: doc => edits(doc, 0, doc.lineCount - 1),
    }),
    vscode.languages.registerDocumentRangeFormattingEditProvider(selector, {
      provideDocumentRangeFormattingEdits: (doc, range) => edits(doc, range.start.line, range.end.line),
    }),
  );
}

function deactivate() {}

module.exports = { activate, deactivate };
