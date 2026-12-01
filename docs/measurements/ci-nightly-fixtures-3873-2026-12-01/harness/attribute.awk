# Attributes the wall time between consecutive xtrace lines to the fixture's top-level line that was running.
# Input lines: +[+...]TS LINENO FUNC BASH_LINENO... COMMAND
/^\++[0-9]+\.[0-9]+ / {
    ts = substr($1, match($1, /[0-9]/)); line = $2; func = $3
    n = 0; for (i = 4; i <= NF && $i ~ /^[0-9]+$/; i++) stack[++n] = $i
    # Top-level frame: for `source` the line itself; inside functions, the call site in the sourced file (n-1th entry).
    if (func == "main") top = line; else top = (n >= 3 ? stack[n - 2] : line)
    if (prev_ts != "") { spent[prev_top] += ts - prev_ts }
    prev_ts = ts; prev_top = top
}
END { for (t in spent) printf "%8.2f %s\n", spent[t], t }
