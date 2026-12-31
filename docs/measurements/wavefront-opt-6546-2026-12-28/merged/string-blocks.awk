# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Add per-block visit counts to the diagnostic per-function counter, within
# its pushfq and popfq. Refuse a different code layout for these two functions.
BEGIN {
    split("9 5 5 6 2 18 2 6 3 2 3 9", size)
}
/^(strlen|memchr):/ { active = 1 }
active && /\.cfi_endproc/ { active = 0 }
active && /addq .*\.Lwf_total/ {
    amount = $2
    gsub(/[$,]/, "", amount)
    if (amount + 0 != size[counter + 1]) exit 1
    printf "\tincq .Lwf_blocks+%u(%%rip)\n", 8 * counter++
}
/^\.Lwf_stop:/ {
    if (counter != 12) exit 1
    print ".Lwf_blocks:"
    print "\t.zero 96"
    ++reports
}
{ print }
END { if (reports != 1) exit 1 }
