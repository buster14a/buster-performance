# The -Wall variant that reports (buster#4647): test-tape's cases for c_tape_wr.c, each a unit the -Wall variant leaves
# for an unused parameter (or the reporting variant's family) under -Wall -Wextra; clang's standard error for each is
# the frozen text (mk.py). A case with `leaves` is one the variant must leave for that reason. A fourth element adds
# options to clang's (buster#4648: -Wpedantic for an empty unit's -Wempty-translation-unit).
HEADERS = {
    "beside.h": "static inline long beside(long x)\n{\n\treturn x+1UL<<3;\n}\n",
    "sub/one.h": "#include \"two.h\"\n",
    "sub/two.h": "#include <found.h>\n",
    "inc/found.h": "static inline long found(long x) { return x - 1 >> 2; }\n",
    "sys/quiet.h": "static inline long quiet(long x) { return x + 1 << 2; }\n",
    "inc/stub.h": "static inline int stub(int fd, int flags)\n{\n\treturn fd;\n}\n",
    "sys/stubs.h": "static inline int sys_stub(int fd, int flags) { return flags; }\n",
}
CASES = [
    ("two-of-three", "int f(int a, int b, int c) { return b; }\n", None),
    ("in-order", "int g(int first, int second,\n      int third)\n{\n\treturn 0;\n}\n", None),
    ("functions", "int f(int x) { return 0; }\nint g(int y) { return y; }\nint h(int z) { return 1; }\n", None),
    ("shift-then-parameter", "long g(long x, long unused) { return x+1<<2; }\n", None),
    ("parameter-then-shift", "int f(int quiet) { return 0; }\nlong g(long x) { return x - 1 >> 2; }\n", None),
    ("pointer-to-function", "int k(int (*fp)(int), int z) { return z; }\n", None),
    ("array", "int k(int a[], int n, const char *names[16]) { return n; }\n", None),
    ("attribute", "int f(int __attribute__((unused)) quiet, int said) { return 0; }\n", None),
    ("later-use", "int n(int s, int arr[s], int t) { return arr[0]; }\n", None),
    ("tabs", "\tint\tf(int\ta,\tint b)\t{ return b; }\n", None),
    ("long-line-number", None, None),
    ("header", "#include <stub.h>\nint f(int x) { return stub(x, 0); }\n", None),
    ("include-stack", "#include \"sub/one.h\"\nint f(int x, int y) { return (int)found(x); }\n", None),
    ("system-header", "#include <stubs.h>\nint f(int x) { return sys_stub(x, 0) + 0 * x; }\nint g(int y) { return 0; }\n", None),
    ("static-inline", "static inline int s(int a, int b) { return a; }\nint f(void) { return s(1, 2); }\n", None),
    ("macro-name", "#define P(n) int n\nint m(P(mm)) { return 0; }\n", "an unused parameter whose name it can't place"),
    ("macro-list", "#define PARAMS (int a, int b)\nint m PARAMS { return a; }\n", "an unused parameter whose name it can't place"),
    ("empty-unit", "", None, ["-Wpedantic"]),
    ("empty-line", "\n", None, ["-Wpedantic"]),
    ("empty-directives", "#define EMPTY 1\n#if EMPTY\n#endif\n\t\n", None, ["-Wpedantic"]),
    ("empty-unterminated", "#define EMPTY 1", None, ["-Wpedantic"]),
]
