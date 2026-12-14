#!/usr/bin/env python3
# quietcases.py: directed units for the skip scan's quiet stretches, each against clang through oracle.py with the
# status it must have (0: the same tokens; 2: the front leaves the path). FRONT=binary tests another build.
import subprocess, sys, os
B = chr(92)
fill = "\n".join(c * 61 for c in "abc")
head = "int start;\n#if 0\n"
tail = "\n#else\nint v0;\n*/\n#endif\nint tail;\n"
cases = []
def case(name, text, want): cases.append((name, text, want))
case("else after plain text", head + fill + tail, 0)
case("else inside a comment that the stretch opens", head + "/* open\n" + fill + tail, 0)
case("else inside a comment open before the stretch", head + "/* open\n# x\n" + fill + tail, 0)
case("else after a comment that ends", head + "/* c\n" + fill + "\n*/" + tail, 0)
case("else after a comment that ends on its line", head + fill + "\n/* c */" + tail, 0)
case("else after a doc comment", head + "/*\n** " + "d" * 70 + "\n** " + "e" * 70 + "\n*/" + tail, 0)
case("else inside a doc comment", head + "/*\n** " + "d" * 70 + "\n** " + "e" * 70 + tail, 0)
case("a /* in a string, then else", head + fill + '\n"/*"' + tail, 0)
case("a /* in a line comment, then else", head + fill + "\n// has /* in it" + tail, 0)
case("a */ in a string after a real opener", head + "/* open\n" + fill + '\n"*/"' + tail, 0)
case("/*/ then else", head + fill + "\n/*/" + tail, 0)
case("*/* then else", head + fill + "\n*/*" + tail, 0)
case("a comment and /*/ then else", head + "/* c\n" + fill + "\n/*/" + tail, 0)
case("a spliced line before the else", head + fill + " " + B + tail, 0)
case("a line comment spliced onto the else", head + fill + "\n// c " + B + tail, 0)
case("a spliced opener", head + fill + "\n/" + B + "\n* x" + tail, 2)
case("a comment's end, a splice and a star", head + "/* c\n" + fill + "\n*/" + B + "\n* x" + tail, 2)
case("a slash, a splice and a comment's end, in a comment", head + "/* c\n" + fill + "\n/" + B + "\n*/" + tail, 0)
case("a digraph for the else", head + fill + "\n%:else\nint v0;\n*/\n#endif\nint tail;\n", 2)
case("a percent and a colon apart", head + fill + "\n% :else\nint v0;\n*/\n#endif\nint tail;\n", 0)
case("a raw string before the else", head + fill + '\nR"x(' + tail, 3)
case("a spliced opener and a comment's end, outside", head + fill + "\n/" + B + "\n*/ x" + tail, 2)
case("a slash, a backslash, a space, a newline and a comment's end", head + fill + "\n/" + B + " \n*/ x" + tail, 2)
case("a raw string with L before the else", head + fill + '\nLR"x(' + tail, 3)
case("a raw string with u8 before the else", head + fill + '\nu8R"x(' + tail, 3)
case("a raw string with U before the else", head + fill + '\nUR"x(' + tail, 3)
case("a raw string with u before the else", head + fill + '\nuR"x(' + tail, 3)
case("an R and a quote after a word's letter", head + fill + '\n"INTEGER"' + tail, 0)
case("else after a comment on its line", head + fill + "\n/* c */ #else\nint v0;\n*/\n#endif\nint tail;\n", 0)
case("else after a comment's end on its line", head + "/* c\n" + fill + "\n*/ #else\nint v0;\n*/\n#endif\nint tail;\n", 0)
case("a hash that starts no line", head + fill + "\nx #else\nint v0;\n*/\n#endif\nint tail;\n", 0)
case("a directive whose line a backslash carries on", head + fill + "\n#define Q 1 " + B + tail, 0)
case("a directive whose line opens a comment", head + fill + "\n#define Q 1 /* open" + tail, 0)
case("a directive whose line ends in /*/", head + fill + "\n#define Q 1 /*/" + tail, 0)
case("a directive whose line ends a comment and opens one", head + fill + "\n#define Q 1 /* c */*" + tail, 0)
case("a directive whose line has a comment", head + fill + "\n#define Q 1 /* c */" + tail, 0)
case("a directive whose line has a raw string's start", head + fill + '\n#define Q R"x(' + tail, 3)
case("a directive whose line has a quote before a comment's start", head + fill + "\n#error it's /* odd" + tail, 0)
case("directives in a row, then else in a comment", head + "#define A 1\n#define B 2 /* c */\n#ifdef X\n#endif\n/* open\n#define C 3" + tail, 0)
case("directives in a row, then else", head + "#define A 1\n  # define B 2 /* c */\n#ifdef X\n#else\n#endif // x */\n#define C 3" + tail, 0)
case("a nested conditional with its own else", head + fill + "\n#if 1\n#else\n#endif\n" + fill + tail, 0)
case("an indented directive after a quiet stretch", head + fill + "\n   \t#else\nint v0;\n*/\n#endif\nint tail;\n", 0)
case("a mark, white space to the block's end and beyond, then a hash", head + "x # y" + " " * 100 + "#else\nint v0;\n*/\n#endif\nint tail;\n", 0)
for k in range(55, 63):
    case("a mark, then a hash as a later block's first byte %d" % k, head + "x # y" + "x" * k + "#else\nint v0;\n*/\n#endif\nint tail;\n", 0)
case("a long line before the else", head + "x" * 200 + tail, 0)
case("a long line with an opener before the else", head + "x" * 100 + "/*" + "y" * 100 + tail, 0)
case("a mark far into the first line", head + "x" * 100 + " # y\n" + fill + tail, 0)
case("a carriage return before the else's line", head + fill + "\r" + tail, 0)
case("a backslash, a space and the newline before the else", head + fill + " " + B + " " + tail, 2)
# What a block's last byte and the next block's first make together (the scan starts at the #if line's newline).
for pad in range(54, 65):
    case("a slash, then a splice and a star, across blocks %d" % pad, head + "x" * pad + " /" + B + "\n* comment" + tail, 2 if True else 0)
    case("an R, then a quote, across blocks %d" % pad, "int start;\n#if 0\n" + " " * pad + 'R"x(INTEGER"/**/ call(a, b);\n# else\nint v0;\n\n*/\n#endif\nint w1;\n', 3)
    case("a slash before a quiet stretch's splice and star %d" % pad, head + "x # y" + "x" * pad + "/" + B + "\n* " + fill + tail, 2)
front = os.environ.get('FRONT')
os.makedirs('/tmp/claude-0/quietcases', exist_ok=True)
bad = 0
for n, (name, text, want) in enumerate(cases):
    path = '/tmp/claude-0/quietcases/c%d.c' % n
    open(path, 'w', newline='').write(text)
    r = subprocess.run(['python3', '/home/user/work/front/oracle.py', 'check', '--quiet', '--', '--predefines', '/home/user/work/front/predefines-host.h', path], capture_output=True, text=True, env=dict(os.environ))
    if r.returncode != want:
        bad += 1
        print('WRONG %d (want %d): %s  [%s]' % (r.returncode, want, name, path))
print('%d cases, %d wrong' % (len(cases), bad))
sys.exit(1 if bad else 0)
