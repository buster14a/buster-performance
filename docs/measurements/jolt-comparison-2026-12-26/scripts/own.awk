NR == FNR { own[$1] = 1; next }
/^ *[0-9,]+ *\(/ {
    n = $1; gsub(",", "", n)
    f = $0; sub(/^[^:]*:/, "", f); sub(/ \[.*/, "", f); sub(/'.*/, "", f); sub(/\.(constprop|isra|part|cold|llvm).*/, "", f)
    all += n
    if (f in own || f == "main" || f == "jolt_main") { mine += n } else { lib[f] += n }
}
END { printf "%d %d", mine, all }
