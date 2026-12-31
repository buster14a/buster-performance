# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Generate calls separately from the functions under test. Each function should return n.
BEGIN {
    for (i = 1; i <= 87; ++i) arg[i] = "&glob"
    arg[5] = "&q"
    arg[6] = arg[81] = arg[83] = "&aa"
    arg[7] = arg[8] = "values"
    for (i = 9; i <= 13; ++i) arg[i] = "&box"
    arg[14] = arg[21] = arg[47] = arg[53] = arg[55] = arg[56] = arg[72] = arg[80] = arg[82] = "&ordinary"
    arg[15] = arg[16] = arg[19] = ""
    arg[20] = "get"
    arg[25] = arg[48] = arg[57] = "&atomic_source"
    arg[26] = "invoke"
    arg[49] = arg[75] = "&ap"
    arg[78] = "array"
    arg[79] = "&array"
    arg[84] = "&pointers"
    arg[85] = "&group"
    arg[86] = "group"
    arg[87] = "pointers"
    for (i = 1; i <= 87; ++i) printf "VERIFY(f%02d, %s);\n", i, arg[i]
}
