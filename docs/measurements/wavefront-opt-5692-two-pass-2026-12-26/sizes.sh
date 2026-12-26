set -eu
pattern=' wf_b2_(soa_(live_|dce_|seed_homes|fill_loops|count_live_insts|phis_take_homes|homes_behind|z?alloc$)|compute_(rpo|exact_loop_depth|idom)|sweep_loops|place_(swept_)?loops|nest_loop|loop_behind|loops_by_dominators)'
for arm in "$@"; do
    for pad in 0 512 1024; do
        nm -S --size-sort "$arm-$pad" | grep -E "$pattern" > "log/$arm-$pad.text"
        bytes=0
        while read -r address size kind name; do
            bytes=$((bytes + 16#$size))
        done < "log/$arm-$pad.text"
        echo "$arm-$pad $bytes bytes"
    done
done
