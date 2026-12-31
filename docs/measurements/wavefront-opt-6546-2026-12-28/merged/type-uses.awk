# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Feed the 1,024 declarations from type-paths --source on stdin.
# Set -v used=N with N a power of two from 1 to 1024, or 0 for an empty body.
# Set -v direct=1 to spell the type of copy using the typedef.
BEGIN {
    if (used != 0 && (used < 1 || used > 1024 || 1024 % used != 0)) exit 2
}
{
    n = int((NR - 1) / 10)
    if (direct && $2 ~ /^__typeof__/)
        $2 = "T" n
    # The input to the test loader forced a layout. Exercise deferred records here.
    if ($1 == "struct" && $3 ~ /^instance/) printf "extern "
    print
}
END {
    if (NR != 10240) exit 1
    print "int tag(int n) { return n; }"
    for (i = 0; i < used; ++i) {
        n = (i * 621 + 117) % 1024
        printf "unsigned query%d(void) {\n", n
        printf "  T%d p = callback%d(copy%d);\n", n, n, n
        shape = n < 512 ? "**%s" : "*(*%s)[1]"
        printf "  return (unsigned)" shape, "p"
        printf " ^ (unsigned)" shape, "instance" n ".field"
        printf " ^ (unsigned)" shape, "orig" n
        printf " ^ (unsigned)" shape ";\n}\n", "copy" n
    }
}
