# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Read the output of type-uses.awk, produce a separate C17 implementation
# of the referenced objects and functions with an independent value check.
BEGIN {
    print "static unsigned errors, calls;"
    print "extern int tag(int);"
}
NR <= 10240 { print; next }
$1 == "unsigned" && $2 ~ /^query/ {
    n = $2
    sub(/^query/, "", n); sub(/\(.*/, "", n)
    if (n < 0 || n + 0 >= 1024 || seen[n]++) exit 2
    # Distinct objects for the returned pointer, the member, orig and copy.
    # Each four-bit group of the result pins exactly one source.
    for (j = 0; j < 4; j++) {
        item = n "x" j
        value = ((n * (j * 2 + 1) + 3 * j + 7) % 15 + 1) * (16 ^ j)
        sum[n] += value
        printf "static I%d value%s = %d;\n", n, item, value
        init = n + 0 >= 512 ? "{ 0, &value" item ", 0 }" : "&value" item
        printf "static Cell%d slot%s = %s;\n", n, item, init
    }
    printf "static T%d answer%d(T%d a) {\n", n, n, n
    printf "    if (a != &slot%dx3) ++errors;\n", n
    printf "    ++calls;\n    return &slot%dx0;\n}\n", n
    printf "Proc%d callback%d = answer%d;\n", n, n, n
    printf "struct Box%d instance%d = { &slot%dx1, 381L };\n", n, n, n
    printf "T%d orig%d = &slot%dx2;\n", n, n, n
    printf "T%d copy%d = &slot%dx3;\n", n, n, n
    printf "extern unsigned query%d(void);\n", n
    order[count++] = n
}
END {
    if (NR != 10241 + count * 4 || count != used) exit 3
    print "int main(void) {"
    print "    if (tag(367) != 367) return 1;"
    for (i = 0; i < count; i++) {
        n = order[i]
        printf "    if (query%d() != %du || errors || calls != %du) return 2;\n", n, sum[n], i + 1
    }
    printf "    return calls != %du;\n}\n", count
}
