# Reads benchmark outputs named BENCH.ARM.ROUND.txt. A row is a line number of a benchmark; its value is the first
# number on the line that a time unit follows (ns, us, µs, ms, s). Prints, per benchmark, each row's median per arm and
# the head/base ratio, then the ratios' median, least and greatest.
function median(values, n,    i, j, t) {
    for (i = 2; i <= n; i++) { t = values[i]; for (j = i - 1; j >= 1 && values[j] > t; j--) values[j + 1] = values[j]; values[j + 1] = t }
    return n % 2 ? values[(n + 1) / 2] : (values[n / 2] + values[n / 2 + 1]) / 2
}
FNR == 1 { n = split(FILENAME, parts, "/"); split(parts[n], name, "."); bench = name[1]; arm = name[2] }
{
    if (match($0, /[0-9]+(\.[0-9]+)?[ ]*(ns|us|µs|ms|s)([ ,:;]|$)/)) {
        value = substr($0, RSTART, RLENGTH) + 0
        key = bench SUBSEP FNR
        count[key, arm]++
        sample[key, arm, count[key, arm]] = value
        label = $0; sub(/[0-9]+(\.[0-9]+)?[ ]*(ns|us|µs|ms|s).*/, "", label); gsub(/^[ \t]+|[ \t]+$/, "", label)
        labels[key] = label; rows[bench] = (FNR > rows[bench]) ? FNR : rows[bench]; benches[bench] = 1
    }
}
END {
    for (bench in benches) {
        m = 0
        for (line = 1; line <= rows[bench]; line++) {
            key = bench SUBSEP line
            if (!((key, "base") in count) || !((key, "head") in count)) continue
            for (i = 1; i <= count[key, "base"]; i++) b[i] = sample[key, "base", i]
            for (i = 1; i <= count[key, "head"]; i++) h[i] = sample[key, "head", i]
            mb = median(b, count[key, "base"]); mh = median(h, count[key, "head"])
            if (mb <= 0) continue
            ratio = mh / mb; ratios[++m] = ratio
            if (verbose || ratio > 1.03 || ratio < 0.97) printf "%s:%d  %-44s base %10.3f  head %10.3f  ratio %.3f\n", bench, line, substr(labels[key], 1, 44), mb, mh, ratio
        }
        if (m) { lo = ratios[1]; hi = ratios[1]; for (i = 1; i <= m; i++) { if (ratios[i] < lo) lo = ratios[i]; if (ratios[i] > hi) hi = ratios[i]; r[i] = ratios[i] }; printf "== %s: %d rows, ratio median %.4f, least %.3f, greatest %.3f\n", bench, m, median(r, m), lo, hi }
    }
}
