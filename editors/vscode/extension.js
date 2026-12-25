// extension.js: X16 Logo's formatter for VS Code: Format Document,
// Format Selection and format on save, with the F7 rules (logofmt.js).
'use strict';

const vscode = require('vscode');
const { formatLines } = require('./logofmt');

// edits for the lines from..to (0-based, inclusive) that F7 would change.
// The whole document is formatted either way: a line's indent depends on
// the TO and the open brackets above it.
function edits(doc, from, to) {
  const lines = [];
  for (let i = 0; i < doc.lineCount; i++) lines.push(doc.lineAt(i).text);
  const tidy = formatLines(lines);
  const out = [];
  for (let i = from; i <= to; i++) {
    if (tidy[i] !== lines[i]) out.push(vscode.TextEdit.replace(doc.lineAt(i).range, tidy[i]));
  }
  // F7 ends the text with a new line
  const last = doc.lineAt(doc.lineCount - 1);
  if (to === doc.lineCount - 1 && !last.isEmptyOrWhitespace) {
    out.push(vscode.TextEdit.insert(last.range.end, doc.eol === vscode.EndOfLine.CRLF ? '\r\n' : '\n'));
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
