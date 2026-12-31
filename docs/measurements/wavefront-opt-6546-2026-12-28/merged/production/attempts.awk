# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Expand the four sets of per-unit hash logs into one table in compiler order.
# In the last three columns '=' means equal to the immediately preceding arm.
BEGIN {
    OFS = "\t"
    split("parent corrected resolved early", label)
    print "unit","function","live","bytes_or_reason","merge","fix","resolved","early"
}
{
    name = $1
    suffix = kind == "main" ? ".o.stream" : ".stream"
    for (i = 1; i <= 4; i++) file[i] = root "/" label[i] "/" kind "/" name suffix
    for (;;) {
        eof = 0
        for (i = 1; i <= 4; i++) {
            status = getline line < file[i]
            if (status < 0) exit 2
            if (status == 0) { eof++; continue }
            n = split(line, f)
            if (f[1] != "wf_stream") exit 3
            if (i == 1) { id = f[2]; live = f[3]; size = f[4] }
            if (f[2] != id || f[3] != live || f[4] != size) exit 4
            if (live == "refused") {
                if (n != 4) exit 5
                hash[i] = "-"
            } else {
                if (n != 5 || length(f[5]) != 64) exit 6
                hash[i] = f[5]
            }
        }
        if (eof == 4) break
        if (eof || hash[3] != hash[4] || (kind == "main" && (hash[1] != hash[2] || hash[2] != hash[3]))) exit 7
        print name,id,live,size,hash[1],(hash[1] == hash[2] ? "=" : hash[2]),(hash[2] == hash[3] ? "=" : hash[3]),"="
    }
    for (i = 1; i <= 4; i++) close(file[i])
}
