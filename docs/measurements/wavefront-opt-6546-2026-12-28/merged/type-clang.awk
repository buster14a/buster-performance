# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Count Clang's mandatory volatile and atomic accesses per generated query.
BEGIN { OFS="\t"; print "query","v_pointer","v_integer","v_store","atomic_load","v_atomic_load" }
/^define .*@query/ {
    n = $0
    sub(/^.*@query/, "", n); sub(/\(.*/, "", n)
    if (n !~ /^[0-9]+$/ || n + 0 >= 1024 || seen[n]++) exit 2
    active = 1
    vp = vi = vs = a = av = 0
}
active && /load volatile ptr/ { ++vp }
active && /load volatile i32/ { ++vi }
active && /store volatile ptr/ { ++vs }
active && /load atomic (volatile )?i32/ {
    if ($0 !~ /seq_cst/) exit 3
    ++a
    if ($0 ~ /volatile/) { ++av; ++vi }
}
active && /^}/ {
    v0 = int(n / 128) % 2
    v1 = int(n / 16) % 2
    v2 = int(n / 2) % 2
    is_atomic = int(n / 4) % 2
    print n,vp,vi,vs,a,av
    if (vp != 5*v0 + 4*v1 || vi != 4*v2 || vs != v0 || a != 4*is_atomic || av != 4*is_atomic*v2) {
        print "mismatch", n,vp,vi,vs,a,av > "/dev/stderr"
        ++errors
    }
    active = 0
    ++count
}
END { if (count != 1024 || errors) exit 4 }
