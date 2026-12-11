#!/usr/bin/env python3
"""make_more_test.py > tests/more.lg

The MORE test: Logo lines with the keys answered at each "-- more --"
in between (the test builds read keys from the same input). Space is a
page more, Return a line more, q stops."""
import sys

t = ['; MORE: pages of 29 rows of 40 characters; keys after each line\n']
t.append('more repeat 70 [print repcount]\n' + ' ' + '\r' + ' ' + '\n')
t.append('print "after\n')
t.append('more repeat 100 [print repcount]\n' + 'q' + '\n')
t.append('print "back\n')
# a long list wraps: rows, not lines, are counted
t.append('more show primitives\n' + ' ' + '\n')
# paging ends at the prompt: this prints without stopping
t.append('repeat 35 [print repcount]\n')
# output to a file isn't paged
t.append('openwrite "more.txt\nsetwrite "more.txt\nmore repeat 40 [print repcount]\n'
         'setwrite []\nclose "more.txt\nprint "filed\n')
sys.stdout.buffer.write(''.join(t).encode('latin-1'))
