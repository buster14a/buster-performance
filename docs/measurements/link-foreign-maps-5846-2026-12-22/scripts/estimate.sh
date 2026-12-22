#!/bin/bash
# A cost a byte and a cost a string of #4444's merge, fitted (least squares, no constant) to the -g inputs' difference
# in convert.debug between the default and --no-merge-debug-strings, and what it says of the literals.
# usage: estimate.sh RESULTS_DIR
cd "$1" || exit 1
v() { awk -F'\t' -v c="$2" -v k="$3" '$1 == c && $2 == k { print $3 }' "$1"; }
census() { grep "^census $2 " $1/check.txt | head -1 | sed "s/.* $3 \([0-9]*\).*/\1/"; }
for mode in 1t mt; do
    {
        for i in synth_g buster_self synthcpp_g; do
            [ -s $i/$mode.tsv ] || continue
            echo "fit $i $(census $i debug-strings bytes) $(census $i debug-strings strings) $(v $i/$mode.tsv default convert.debug) $(v $i/$mode.tsv plain-debug convert.debug)"
        done
        for i in synth_o synth_g buster_self synthcpp_o synthcpp_g; do
            [ -s $i/$mode.tsv ] || continue
            echo "use $i $(census $i strings1 bytes) $(census $i strings1 entries) $(v $i/$mode.tsv probe probe.merge)"
        done
    } | awk -v mode=$mode '
        $1 == "fit" { n += 1; b[n] = $3; s[n] = $4; t[n] = ($5 - $6) * 1e6; name[n] = $2
                      bb += $3 * $3; ss += $4 * $4; bs += $3 * $4; bt += $3 * t[n]; st += $4 * t[n] }
        $1 == "use" && !solved { solved = 1; d = bb * ss - bs * bs; B = (bt * ss - st * bs) / d; S = (st * bb - bt * bs) / d
                      printf "%s: %.4f ns a byte, %.2f ns a string\n", mode, B, S
                      for (i = 1; i <= n; i += 1) printf "  %-12s %11d bytes %8d strings: measured %7.3f ms, fitted %7.3f\n", name[i], b[i], s[i], t[i] / 1e6, (B * b[i] + S * s[i]) / 1e6 }
        $1 == "use" { printf "  literals of %-12s %9d bytes %7d strings: estimated %6.3f ms, the probe %6.3f\n", $2, $3, $4, (B * $3 + S * $4) / 1e6, $5 }'
done
