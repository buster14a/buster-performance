# Prints test-direct's frozen cases of pass A's reading: each text with the marks the scan gives it now (reviewed by
# hand where they were first frozen).
import subprocess
cases = [
    # (text, c23, raw_strings, comment)
    ('x = "a\\"b" + \'c\' + \'\\\'\' - "" - \'\';', 0, 0, "literals: an escaped quote doesn't close one, and an empty one is its quote's tail"),
    ('/* a */ b // c\nd /* e\nf */ g', 0, 0, "comments: a line comment ends before its newline"),
    ('"/*" a \'"\' b "//" c /* " \' */ d // " \'\ne', 0, 0, "a literal hides a comment's start, and a comment a quote"),
    ('a /*/ b */ c /**/ d /***/ e /*//*/ f /', 0, 0, "\"/*/\" opens a comment and doesn't close it"),
    ('a / * b * / c / / d * e', 0, 0, "no comment"),
    ('\'\\\\\' "\\\\" \'\\\'\' "\\\\\\"" code "x\\\\"', 0, 0, "backslashes in pairs"),
    ('// c \\\nstill the comment\ncode // d \\\r\nmore\r\ncode', 0, 0, "a line comment goes on past a backslash and a newline, or \"\\r\\n\""),
    ('a // c \\ \nb // d \\\t \r\ne // f \\ g\nh', 0, 0, "... and ends at a newline after a backslash and blanks, where the full pipeline's goes on: the direct path leaves"),
    ('"cut\ncode "x \'cut\ncode', 0, 0, "a newline cuts a literal"),
    ('"spliced \\\n string" code "another \\ \t\nline" code "crlf \\\r\nline" x', 0, 0, "... unless a line splice ends there, blanks before its newline or not"),
    ('#define A 1\n  # if 0\nx # y ## z\n/* c */ #endif\n \\\n# x\ny \\\n# z\n', 0, 0, "a directive's '#' is its line's first character, past blanks, comments and a splice"),
    ('#\n#\n  #\n/* c */#\n// l \\\n#\n#', 0, 0, "... and a '#' in a comment that a splice carries on is none"),
    ('a "b" /* c\n#if\n*/ # d\n"e\n#f', 0, 0, "... nor one after a comment that started on another line's text"),
    ('#if 0\n"\\ \n=/*\n#else\n#endif', 0, 0, "a literal that a splice carries on hides the next line's comment start"),
    ('a = b + \\\n  c; "d" \\\r\n \'e\' f \\ g', 0, 0, "a backslash in code escapes nothing: a line splice's, a stray one"),
    ('x \\"y z" \\\\\'w\' \\\n"v" and_text_after_it_so_that_the_block_after_the_backslash_is_the_kernels_too ; and_more_of_it_past_another_block', 0, 0, "... nor the quote right after it, in its block or the next"),
    ('a \\"b c" d and_text_after_it_with_no_newline_and_no_quote_for_two_blocks_more_so_that_the_block_after_the_backslash_is_the_kernels_and_nothing_ends_a_misread_string', 0, 0, "... with the backslash its block's last byte and the quote the next one's first"),
    ('a \\u00e9 b', 0, 0, "a universal character name's backslash in code leaves"),
    ('a \\\nu00e9 b', 0, 0, "... past a line splice too"),
    ('"\\u00e9" /* \\u00e9 */ // \\U0001\nx', 0, 0, "... and none in a literal or a comment"),
    ('a /* open', 0, 0, "a comment the file's end cuts leaves"),
    ('x = R"(raw)" y', 0, 0, "without raw string literals, R is a name before a string"),
    ('x = R"(raw)" y', 0, 1, "with them, a raw string literal leaves"),
    ('x = u8R"x(raw)x" y LR"(z)"', 0, 1, "... with a prefix too"),
    ('x = "R" R y', 0, 1, "... and a string that holds an R is none"),
    ("x = 1'000 /* c */;", 1, 0, "C23: an apostrophe after a number's character with a comment after it on its line is a doubt"),
    ("x'\\\\'{ != #", 1, 0, "... and none where nothing after it is hidden either way"),
    ("a = 0x1p-'3' // c", 1, 0, "... after an exponent's sign"),
    ("b = 'c' + d' /* e */ f", 1, 0, "... the second of a line's, after a name"),
    ("1'2 \\u00e9", 1, 0, "... with a universal character name after it"),
]
def cstr(s):
    out = ''
    for ch in s:
        if ch == '\\': out += '\\\\'
        elif ch == '"': out += '\\"'
        elif ch == '\n': out += '\\n'
        elif ch == '\r': out += '\\r'
        elif ch == '\t': out += '\\t'
        else: out += ch
    return '"' + out + '"'
def tool_escape(s):
    out = ''
    for ch in s:
        if ch == '\\': out += '\\\\'
        elif ch == '\n': out += '\\n'
        elif ch == '\r': out += '\\r'
        elif ch == '\t': out += '\\t'
        else: out += ch
    return out
for text, c23, raw, comment in cases:
    args = ['./scanmarks'] + (['--c23'] if c23 else ['--raw'] if raw else [])
    out = subprocess.run(args, input=(tool_escape(text) + '\n').encode(), capture_output=True).stdout.decode().split('\n')
    marks_line = out[1].strip()
    marks = marks_line.split('"')[1]
    leave, doubts = [x.strip(' },') for x in marks_line.split('"')[2].split(',')[1:3]]
    assert len(marks) == len(text), (text, marks)
    print('        // %s%s' % (comment[0].upper() + comment[1:] if not comment.startswith('...') else comment, '.'))
    print('        { %s,' % cstr(text))
    print('          %s, %s, %s, %s, %s },' % (cstr(marks), 'true' if c23 else 'false', raw, leave, doubts))
