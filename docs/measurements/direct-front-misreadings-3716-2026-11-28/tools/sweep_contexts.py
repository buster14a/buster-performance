# sweep_contexts.py DIR: the misread texts in other readers' contexts (#3716): a string's splices in a macro's argument
# read a token at a time, a `//` comment's blank splice in text, on a directive's line, in a skipped group and at a
# file's end, and a skipped literal's splices after an escaped backslash, in a character constant and across blocks.
import os, sys
out = sys.argv[1]
os.makedirs(out, exist_ok=True)
os.chdir(out)
pad = 'int pad;\n' * 20
long = 'a' * 300
def w(name, text):
    open(name, 'w', newline='').write(text)
w('arg-long-string.c', '#define M(x) x\nconst char* t = M("%s\\\n%s");\nint c = __LINE__;\n' % (long, long) + pad)
w('arg-short-string.c', '#define M(x) x\nconst char* t = M("ab\\\ncd");\nint c = __LINE__;\n' + pad)
w('arg-dot.c', '#define M(x, y) x\nconst char* t = M("ab\\\ncd", 1.5);\nint c = __LINE__;\n' + pad)
w('arg-crlf.c', '#define M(x, y) x\nconst char* t = M("ab\\\r\ncd", 1.5);\nint c = __LINE__;\n' + pad)
w('lc-skip.c', 'int a;\n#if 0\n// comment \\ \n#endif\n#endif\nint c = __LINE__;\n' + pad)
w('lc-define.c', '#define X 1 // comment \\ \nint y;\nint c = X + __LINE__;\n' + pad)
w('lc-define-tab-cr.c', '#define X 1 // comment \\\t \r\nint y;\nint c = X + __LINE__;\n' + pad)
w('lc-text-many.c', 'int a; // one \\ \nint b; // two \\  \t \nint d;\nint c = __LINE__;\n' + pad)
w('lc-tail.c', pad + 'int a; // one \\ \nint b;\nint c = __LINE__;\n')
w('skip-escape-splice.c', '#if 0\n"ab\\\\\ncd" /* c\n#else\n*/ int x;\n#endif\nint c = __LINE__;\n' + pad)
w('skip-escape-splice2.c', '#if 0\n"ab\\\\\ncd" x /* c\n#endif\n*/ int x;\n#endif\nint c = __LINE__;\n' + pad)
w('skip-char-splice.c', "#if 0\n'\\ \n' /* \n#else\n*/\n#endif\nint c = __LINE__;\n" + pad)
w('skip-string-tab-crlf.c', '#if 0\nx "a\\ \t\r\nb /* \n#else\n*/\n#endif\nint c = __LINE__;\n' + pad)
w('skip-string-nosplice.c', '#if 0\nx "a\\ b" /* c */\n#else\nint y;\n#endif\nint c = __LINE__;\n' + pad)
w('skip-two-blocks.c', '#if 0\n' + 'x' * 60 + ' "a' + 'b' * 70 + '\\ \n /* \n#else\n*/\n#endif\nint c = __LINE__;\n' + pad)
