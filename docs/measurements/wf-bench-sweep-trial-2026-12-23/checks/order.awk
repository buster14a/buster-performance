# Is every sample the one expected next: rounds from 1, slots from 0, arms in order within a copy, other then self?
BEGIN { split("main head head-again main-again", arm, " ") }
FNR == 1 { if (n) files++; n = 0 }
/^sample / {
  for (i = 2; i <= NF; i++) { split($i, a, "="); v[a[1]] = a[2] }
  slots = 8 * copies(FILENAME); u = int((n % slots) / 2)
  if (v["round"] != int(n / slots) + 1 || v["slot"] != n % slots || v["label"] != arm[u % 4 + 1] || v["copy"] != int(u / 4) || v["state"] != (n % 2 ? "self" : "other")) { bad++; if (bad < 4) print FILENAME ": " $0 }
  n++; total++
}
END { printf "%d files, %d samples, %d out of order\n", files + 1, total, bad + 0 }
function copies(f) { return f ~ /-again\.raw$/ ? 4 : 2 }
