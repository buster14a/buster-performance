# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# buster#4388: the MADV_COLLAPSE calls of an `strace -f -T` trace, by result: count, total, mean and longest time,
# with calls split by strace's <unfinished ...> and <... resumed> joined by process.
#   awk -f collapses.awk TRACE
/MADV_COLLAPSE/ && /unfinished/ { pending[$1] = 1; next }
/MADV_COLLAPSE\)/ { take($0); next }
/madvise resumed/ && ($1 in pending) { take($0); delete pending[$1] }
function take(line,    result, parts, seconds, key)
{
    result = line
    sub(/.*\) = /, "", result)
    split(result, parts, " <")
    seconds = parts[2]
    sub(/>.*/, "", seconds)
    key = parts[1]
    sub(/ \(.*/, "", key)
    count[key] += 1
    total[key] += seconds
    if (seconds > longest[key]) longest[key] = seconds
}
END { for (k in count) printf "%-12s calls %5d total %9.3f ms mean %8.3f ms longest %8.3f ms\n", k, count[k], total[k] * 1000, total[k] * 1000 / count[k], longest[k] * 1000 }
