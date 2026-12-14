# Odd files: endings without a newline, BOM, NUL, CR, form feed, bytes >= 0x80, $, UCNs; in main files and headers.
import h, sys
P=b'int printf(const char *, ...);\n'
M=b'int main(void) { printf("%d\\n", V); return 0; }'
items=[]
def add(name, src, flags=("-w",), files=None):
    items.append((name, src, list(flags), files or {}, None))
# main file endings
for nm, end in (("ident", b"\nint tail_ident"), ) : pass
ends = {
 "nl": b"\n", "none": b"", "cr": b"\r", "crlf": b"\r\n", "sp": b" ", "tab": b"\t", "ff": b"\f", "vt": b"\v",
 "bs": b"\\", "bsnl": b"\\\n", "bsbs": b"\\\\\n", "lc": b"// c", "lcbs": b"// c\\", "lcbsnl": b"// c\\\n", "bc": b"/* c */", "bcnl": b"/* c\n*/",
 "hash": b"\n#", "hashsp": b"\n# ", "endif": b"\n#if 1\n#endif", "define": b"\n#define TAILM 1", "definebs": b"\n#define TAILM 1\\", "undef": b"\n#undef TAILM",
 "pragma": b"\n#pragma pack()", "line": b"\n#line 7", "nul": b"\0", "nulnl": b"\0\n", "ctrlz": b"\x1a", "semi": b";", "elsegrp": b"\n#if 0\n#else\n#endif",
 "skip-open-lc": b"\n#if 0\nfoo // x\n#endif", "ifdefnl": b"\n#ifdef X\n#endif\n\n\n", "blank64": b"\n"*64, "sp64": b" "*64, "sp63": b" "*63, "sp65": b" "*65,
}
for k, e in ends.items():
    add("main-end-"+k, b"#define V 1\n"+P+M+e)
    add("hdr-end-"+k, b'#include "e.h"\n'+P+M+b"\n", files={"e.h": b"#define V 1"+e})
    add("hdr-end-code-"+k, b'#include "e.h"\n;\n#define V v\n'+P+M+b"\n", files={"e.h": b"static int v = 1"+e})
    add("hdr-end-guard-"+k, b'#include "e.h"\n#include "e.h"\n'+P+M+b"\n", files={"e.h": b"#ifndef E_H\n#define E_H\n#define V 1\n#endif"+e})
    add("hdr-end-once-"+k, b'#include "e.h"\n#include "e.h"\n'+P+M+b"\n", files={"e.h": b"#pragma once\nenum { V = 1 };"+e})
    add("inc-after-end-"+k, b'#include "e.h"\n#include "f.h"\n'+P+M+b"\n", files={"e.h": b"#define W 1"+e, "f.h": b"#define V W\n"})
# BOM
BOM=b"\xef\xbb\xbf"
add("bom-main", BOM+b"#define V 1\n"+P+M+b"\n")
add("bom-main-directive", BOM+b"#include \"e.h\"\n"+P+M+b"\n", files={"e.h": BOM+b"#define V 1\n"})
add("bom-hdr-guard", b'#include "e.h"\n#include "e.h"\n'+P+M+b"\n", files={"e.h": BOM+b"#ifndef E_H\n#define E_H\nenum { V = 1 };\n#endif\n"})
add("bom-hdr-once", b'#include "e.h"\n#include "e.h"\n'+P+M+b"\n", files={"e.h": BOM+b"#pragma once\nenum { V = 1 };\n"})
add("bom-twice", BOM+BOM+b"#define V 1\n"+P+M+b"\n")
add("bom-middle", b"#define V 1\n"+BOM+P+M+b"\n")
add("bom-only-hdr", b'#include "e.h"\n#define V 1\n'+P+M+b"\n", files={"e.h": BOM})
add("empty-hdr", b'#include "e.h"\n#define V 1\n'+P+M+b"\n", files={"e.h": b""})
add("nl-only-hdr", b'#include "e.h"\n#define V 1\n'+P+M+b"\n", files={"e.h": b"\n"})
add("utf16-bom", b"\xff\xfe#define V 1\n"+P+M+b"\n")
# NUL and control bytes in places
for nm, ins in (("nul", b"\0"), ("x01", b"\x01"), ("x7f", b"\x7f"), ("x80", b"\x80"), ("xff", b"\xff"), ("cr", b"\r"), ("ff", b"\f"), ("vt", b"\v"), ("x1a", b"\x1a"), ("nbsp", b"\xc2\xa0"), ("u2028", b"\xe2\x80\xa8"), ("zwsp", b"\xe2\x80\x8b"), ("bs", b"\x08"), ("esc", b"\x1b"), ("backtick", b"`"), ("at", b"@"), ("dollar", b"$")):
    add("in-code-"+nm, b"#define V 1\n"+P+b"int x"+ins+b";\n"+M+b"\n")
    add("in-ws-"+nm, b"#define V 1\n"+P+b"int "+ins+b" x;\n"+M+b"\n")
    add("in-lcomment-"+nm, b"#define V 1 // a"+ins+b"b\n"+P+M+b"\n")
    add("in-bcomment-"+nm, b"#define V 1 /* a"+ins+b"b */\n"+P+M+b"\n")
    add("in-string-"+nm, b"#define V (int)sizeof(\"a"+ins+b"b\")\n"+P+M+b"\n")
    add("in-char-"+nm, b"#define V ('"+ins+b"' != 0)\n"+P+M+b"\n")
    add("in-directive-ws-"+nm, b"#define"+ins+b"V"+ins+b"1\n"+P+M+b"\n")
    add("after-hash-"+nm, b"#"+ins+b"define V 1\n"+P+M+b"\n")
    add("before-hash-"+nm, ins+b"#define V 1\n"+P+M+b"\n")
    add("in-skipped-"+nm, b"#define V 1\n#if 0\n a"+ins+b"b ' \" \n#endif\n"+P+M+b"\n")
    add("in-include-name-"+nm, b"#define V 1\n#if 0\n#include \"a"+ins+b"b\"\n#endif\n"+P+M+b"\n")
    add("in-macro-body-"+nm, b"#define W 1"+ins+b"\n#define V W\n"+P+M+b"\n")
    add("in-stringified-"+nm, b"#define S(x) #x\n#define V (int)sizeof(S(a"+ins+b"b))\n"+P+M+b"\n")
    add("in-if-"+nm, b"#if 1"+ins+b"\n#define V 1\n#else\n#define V 2\n#endif\n"+P+M+b"\n")
    add("in-ident-"+nm, b"#define V a"+ins+b"b\nstatic int a"+ins+b"b = 3;\n"+P+M+b"\n")
# line endings
SRC=b"#define V \\\n 1 + \\\n 2\n#if V == 3 /* c\n c */ && 1 // d\nint q;\n#else\n#error no\n#endif\n"+P+M+b"\n"
add("crlf-all", SRC.replace(b"\n", b"\r\n"))
add("cr-all", SRC.replace(b"\n", b"\r"))
add("lfcr-all", SRC.replace(b"\n", b"\n\r"))
add("crlf-mixed", SRC.replace(b"\\\n", b"\\\r\n"))
add("bs-space-nl", SRC.replace(b"\\\n", b"\\ \n"), flags=())
add("bs-tab-nl", SRC.replace(b"\\\n", b"\\\t\n"), flags=())
add("bs-cr-cr-nl", SRC.replace(b"\\\n", b"\\\r\r\n"))
add("crlf-in-string-splice", b"#define V (int)sizeof(\"a\\\r\nb\")\n"+P+M+b"\n")
add("crlf-raw-comment", b"#define V 1 /* a \r\n b \r c */\r\n"+P+M+b"\r\n")
add("crlf-hdr", b'#include "e.h"\r\n'+P+M+b"\r\n", files={"e.h": b"#ifndef E_H\r\n#define E_H\r\n#define V 1\r\n#endif\r\n"})
add("crlf-hdr-once", b'#include "e.h"\r\n#include "e.h"\r\n'+P+M+b"\r\n", files={"e.h": b"#pragma once\r\nenum { V = 1 };\r\n"})
add("crlf-directive-trailing", b"#if 1\r\n#define V 1\r\n#else\r\n#define V 2\r\n#endif\r\n#undef Q\r\n#ifdef V\r\n#endif\r\n#ifndef V\r\n#endif\r\n#line 5\r\n#pragma pack()\r\n"+P+M+b"\r\n", flags=())
if __name__=="__main__":
    h.run_all("odd", items)
