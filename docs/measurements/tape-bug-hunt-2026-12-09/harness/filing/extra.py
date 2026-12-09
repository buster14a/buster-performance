PATCH = [
    ("Same bug as the README's known one (not new): it", "The same bug as the entry above: it"),
    (" (the README's known one is `packed` on a function)", " (as on a function, below)"),
    (" (known, README)", ""),
    ("(-Wvarargs for `va_arg(ap, short)` is in the README's already-found list.)",
     "(-Wvarargs for `va_arg(ap, short)` is quiet on both paths.)"),
    ("Related: The README's known finding (`x == 16777217`).", "Related: the `x == 16777217` entry above."),
]
EXTRA = {'both-paths': '''
## From the first batteries (`harness/wa1.txt`, `harness/wa2.txt`)

BOTH-SILENT, rechecked at main `67317246`:
- `/* a /* b */ int x;` (-Wcomment); `char *s = "??/";` (-Wtrigraphs).
- `#ifndef FOO_H` / `#define FOO_HH` (-Wheader-guard).
- `scanf("%d", x)` with an `int x` (-Wformat).
- `void f(void) __attribute__((packed));` (-Wignored-attributes).
- `void g(const char *, ...) __attribute__((sentinel)); ... g("a", "b");` (-Wsentinel).
- `inline int g(void); int f(void) { return g(); }` (-Wundefined-inline).
- -Wvarargs: `va_start(ap, a)` where `a` is not the last parameter, has a promoted type (`char a`) or is `register`;
  `va_arg(ap, char)`, `va_arg(ap, float)`.
- `typedef int F(void); const F f;` (-Wignored-qualifiers).
- `l: int x;` and a label before `}` (C23 extension warnings).
'''}
