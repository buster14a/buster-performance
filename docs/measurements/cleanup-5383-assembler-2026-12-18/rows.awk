# Reads benchmark outputs named BENCH.ARM.ROUND.txt. A row is a timed line: its value is the first number on the line
# that a time unit follows (ns, us, µs, ms, s). Rows are matched between the arms by name, not by line number, so that
# an arm without some of the other's rows still lines up: the name is the last untimed line before the row (up to its
# first colon), the row's text before its value, and its number among the rows of that name in its file. Prints, per
# benchmark, each row's median per arm and the head/base ratio (all rows with -v verbose=1, else those more than 3%
# apart), the rows only one arm has, then the ratios' median, least and greatest. With -v metric=instructions the value
# is the number before " instructions/" on the same line, for the rows that print one.
function median(values, n,    i, j, t) {
    for (i = 2; i <= n; i++) { t = values[i]; for (j = i - 1; j >= 1 && values[j] > t; j--) values[j + 1] = values[j]; values[j + 1] = t }
    return n % 2 ? values[(n + 1) / 2] : (values[n / 2] + values[n / 2 + 1]) / 2
}
FNR == 1 { n = split(FILENAME, parts, "/"); split(parts[n], name, "."); bench = name[1]; arm = name[2]; context = ""; delete seen }
{
    if (match($0, /[0-9]+(\.[0-9]+)?[ ]*(ns|us|µs|ms|s)([ ,:;]|$)/)) {
        value = substr($0, RSTART, RLENGTH) + 0
        if (metric == "instructions") { if (!match($0, /[0-9]+(\.[0-9]+)? instructions/)) next; value = substr($0, RSTART, RLENGTH) + 0; match($0, /[0-9]+(\.[0-9]+)?[ ]*(ns|us|µs|ms|s)([ ,:;]|$)/) }
        label = $0; sub(/[0-9]+(\.[0-9]+)?[ ]*(ns|us|µs|ms|s).*/, "", label); gsub(/^[ \t]+|[ \t]+$/, "", label)
        named = context " | " label
        seen[named]++
        key = bench SUBSEP named SUBSEP seen[named]
        if (!(key in order)) { order[key] = ++rows[bench]; keys[bench, rows[bench]] = key; labels[key] = named; benches[bench] = 1 }
        count[key, arm]++
        sample[key, arm, count[key, arm]] = value
    } else if ($0 !~ /^[ \t]*$/) {
        context = $0; sub(/:.*/, "", context); gsub(/^[ \t]+|[ \t]+$/, "", context)
    }
}
END {
    for (bench in benches) {
        m = 0; only_base = 0; only_head = 0
        for (line = 1; line <= rows[bench]; line++) {
            key = keys[bench, line]
            has_base = (key, "base") in count; has_head = (key, "head") in count
            if (!has_base || !has_head) {
                if (has_base) only_base++; else only_head++
                printf "%s  %-70s only in %s\n", bench, substr(labels[key], 1, 70), has_base ? "base" : "head"
                continue
            }
            for (i = 1; i <= count[key, "base"]; i++) b[i] = sample[key, "base", i]
            for (i = 1; i <= count[key, "head"]; i++) h[i] = sample[key, "head", i]
            mb = median(b, count[key, "base"]); mh = median(h, count[key, "head"])
            if (mb <= 0) continue
            ratio = mh / mb; ratios[++m] = ratio
            if (verbose || ratio > 1.03 || ratio < 0.97) printf "%s  %-70s base %10.3f  head %10.3f  ratio %.3f\n", bench, substr(labels[key], 1, 70), mb, mh, ratio
        }
        if (m) { lo = ratios[1]; hi = ratios[1]; for (i = 1; i <= m; i++) { if (ratios[i] < lo) lo = ratios[i]; if (ratios[i] > hi) hi = ratios[i]; r[i] = ratios[i] }; printf "== %s: %d shared rows, ratio median %.4f, least %.3f, greatest %.3f; %d rows only in base, %d only in head\n", bench, m, median(r, m), lo, hi, only_base, only_head }
    }
}
