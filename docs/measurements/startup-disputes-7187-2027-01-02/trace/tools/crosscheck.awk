# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Independent portable awk cross-checker for Buster #7187 disputed comparisons trace
# (7 cycle holds cyc0..cyc6, persistent 16 distinct tmpfs copy inodes across all 28 rounds).
# Parses hex explicitly without strtonum and forces string comparison on hex fields.
function require(ok, msg) {
    if (!ok) {
        print FILENAME, FNR, "crosscheck mismatch:", msg, substr($0, 1, 120) >"/dev/stderr"
        bad = 1
        exit 2
    }
}

function number(s,    i, a, d) {
    sub(/^0x/, "", s)
    require(s ~ /^[0-9a-f]+$/, "bad hex " s)
    a = 0
    for (i = 1; i <= length(s); i++) {
        d = index("0123456789abcdef", substr(s, i, 1)) - 1
        a = 16 * a + d
    }
    require(a < 9007199254740992, "hex exceeds 2^53")
    return a
}

FILENAME ~ /target-images\.sha256$/ {
    split($2, p, "/")
    image[p[1], substr(p[2], 2)] = $1
    img_n++
    next
}

FILENAME ~ /schedule-28\.tsv$/ {
    if (FNR == 1) next
    r = $2 + 0
    sch_wave[r] = $1 + 0
    sch_cyc[r] = $3 + 0
    sch_row[r] = $4 + 0
    sch_rot[r] = $5 + 0
    sch_copy[r] = $6 + 0
    sch_rel[r] = $9
    sch_arm[r, 0] = $10
    sch_arm[r, 1] = $11
    sch_cname[r, 0] = $12
    sch_cname[r, 1] = $13
    sch_n++
    next
}

FILENAME ~ /lists\.sha256$/ {
    digest[$2] = $1
    next
}

FILENAME ~ /lists\/f0-(0|1056)$/ {
    n = split(FILENAME, fp, "/")
    lname = fp[n]
    require(length($0) == 108, "list line != 108 bytes")
    m = split($1, pp, "/")
    source[lname, FNR] = pp[m]
    list_len[lname] = FNR
    next
}

FILENAME ~ /blocks-meta\.txt$/ {
    if ($1 == "===") {
        b = $2
        blocks++
    }
    if ($1 ~ /^block=/) {
        require($1 == "block=" b, "block header mismatch")
    }
    if ($1 ~ /^copy=/) {
        # copy=a04c00 pad=0 arm=t6p cidx=0 dev=25 ino=123 nlink=1 mode=755 sha256=...
        cname = substr($1, 6)
        cpad = substr($2, 5)
        arm = substr($3, 5)
        dev = substr($5, 5)
        ino = substr($6, 5)
        require($7 == "nlink=1", "copy nlink != 1")
        require("" $9 == "sha256=" image[arm, cpad], "copy sha256 mismatch")
        slot_key = cpad SUBSEP cname
        if (slot_key in persist_ino) {
            require("" persist_dev[slot_key] == "" dev && "" persist_ino[slot_key] == "" ino,
                    "persistent inode changed across cycles for " cpad "/" cname)
        } else {
            require(!seen_ino[dev, ino]++, "reused inode across slots " dev ":" ino)
            persist_dev[slot_key] = dev
            persist_ino[slot_key] = ino
            uniq_copies++
        }
        copies[b, cpad, cname] = ino
        meta_copy_rows++
    }
    if ($1 ~ /^list=/) {
        lname = substr($1, 6)
        require("" $5 == "sha256=" digest[lname], "meta list sha mismatch")
    }
    next
}

FILENAME ~ /elf\/t6[ps]-p(0|1056)\.sections\.tsv$/ {
    if (FNR == 1) next
    n = split(FILENAME, fp, "/")
    base = fp[n]
    split(base, parts, /[.-]/)
    arm = parts[1]
    pad = substr(parts[2], 2)
    if ($5 ~ /A/) {
        v = number($2)
        sz = number($4)
        lo[arm, pad, $1] = v
        hi[arm, pad, $1] = v + sz
        sec_known[arm, pad, $1] = 1
        if (v >= 4194304 && (!(arm SUBSEP pad in min_sec) || v < min_sec[arm, pad])) {
            min_sec[arm, pad] = v
        }
    }
    next
}

FNR == 1 { next }

FILENAME ~ /records\/runs\.tsv$/ {
    pad = $2
    wave = $3 + 0
    r = $4 + 0
    ppos = $9 + 0
    arm = $10
    k = $1 SUBSEP pad SUBSEP r SUBSEP arm
    require(!run[k]++, "duplicate run " k)
    require($1 == "cyc" wave && wave == sch_wave[r], "cycle block mismatch")
    require($5 + 0 == sch_cyc[r] && $6 + 0 == sch_row[r] && $7 + 0 == sch_rot[r], "cycle/row/rot mismatch")
    require("" $8 == "" sch_rel[r], "rel_order mismatch")
    require("" arm == "" sch_arm[r, ppos], "arm mismatch")
    require($11 + 0 == sch_copy[r] && "" $12 == "" sch_cname[r, ppos], "copy mismatch")
    require("" copies[$1, pad, $12] == "" $13, "inode mismatch vs blocks-meta")
    require("" persist_ino[pad, $12] == "" $13, "inode mismatch vs persistent slot")
    lname = "f0-" pad
    require($14 + 0 == list_len[lname], "count mismatch")
    require($15 + 0 == (pad == 0 ? 4 : 21), "target_idx mismatch")
    require("" $16 == (pad == 0 ? "00068.c" : "00181.c"), "target_file mismatch")
    require("" $17 == "" digest[lname], "list sha256 mismatch")
    require($20 + 0 == 0 && $22 + 0 == 0 && $23 + 0 == 0 && $24 + 0 == 0, "major fault or lost perf event")
    require($25 + 0 == $14 + 0 && $26 + 0 == $14 + 0 && $27 + 0 == $14 + 0, "fork/exec/exit != count")
    run_list[k] = lname
    run_len[k] = $14 + 0
    run_launcher[k] = $18 + 0
    run_child_sum[k] = $21 + 0
    run_copy[k] = $12
    runs++
    next
}

FILENAME ~ /records\/children-p(0|1056)\.tsv$/ {
    k = $1 SUBSEP $2 SUBSEP ($3 + 0) SUBSEP $6
    require(k in run, "child for unknown run " k)
    require("" $8 == "" run_copy[k], "child copy mismatch")
    cidx = $9 + 0
    require(cidx == ++child_n[k], "child_idx out of order")
    require("" source[run_list[k], cidx] == "" $11, "child source_base mismatch")
    exp_t = ($11 == ($2 == 0 ? "00068.c" : "00181.c")) ? 1 : 0
    require(($10 + 0) == exp_t, "is_target mismatch")
    require($14 + 0 == 0 && $15 + 0 > 0, "child major fault or zero obj_bytes")
    require($13 + 0 == $16 + 0 + $17 + 0, "wait4 != perf + delta")
    require($18 + 0 == $19 + 0 + $20 + 0, "pre != preU + preK")
    require($21 + 0 == $22 + 0 + $23 + 0, "post != postU + postK")
    require($16 + 0 == $18 + 0 + $21 + 0, "perf != pre + post")
    fixed_tot = $24 + $25 + $26 + $27 + $28
    var_tot = $29 + $30 + $31
    require($21 + 0 == fixed_tot + var_tot, "post != fixed + var")
    sum_w[k] += $13 + 0
    pid[k, cidx] = $12 + 0
    pre_cnt[k, cidx] = $18 + 0
    if (exp_t) {
        require(!target_seen[k]++, "duplicate target child")
        target_at[k] = cidx
        target_perf[k] = $16 + 0
        target_fixed[k] = fixed_tot
        target_var_stack[k] = $29 + $30
        target_var_other[k] = $31 + 0
    }
    children++
    next
}

FILENAME ~ /records\/target-mmaps-p(0|1056)\.tsv$/ {
    k = $1 SUBSEP $2 SUBSEP ($3 + 0) SUBSEP $4
    require(k in run, "mmap for unknown run " k)
    role = $5
    mpid = $6 + 0
    require(mpid == (role == "launcher" ? run_launcher[k] : pid[k, target_at[k]]), "mmap pid mismatch")
    if (role == "launcher" && $11 == "/usr/lib/libc.so.6" && $10 == "r-xp") {
        libc_base[k] = number($7) - number($9)
        libc_lo[k] = number($9)
        libc_hi[k] = number($9) + number($8)
    }
    if (role == "launcher" && $11 == "//anon" && $8 == "0x9000" && $10 == "rw-p") {
        j = ++clones[k]
        clone_sp[k, j] = number($7) + number($8) - 8
    }
    if (role == "target" && $11 == "[stack]") {
        stk_lo[k] = number($7)
        stk_hi[k] = stk_lo[k] + number($8)
    }
    next
}

FILENAME ~ /records\/preexec-p(0|1056)\.tsv$/ {
    k = $1 SUBSEP $2 SUBSEP ($3 + 0) SUBSEP $4
    cidx = $6 + 0
    seq = $10 + 0
    require(k in run, "preexec unknown run")
    require(pid[k, cidx] == $9 + 0, "preexec pid mismatch")
    require(seq == ++pre_seen[k, cidx], "preexec seq mismatch")
    require(($7 + 0) == (cidx == target_at[k] ? 1 : 0), "preexec is_target mismatch")
    require("" source[run_list[k], cidx] == "" $8, "preexec source mismatch")
    require($11 == "U", "unexpected kernel preexec fault")
    a = number($13)
    ip = number($14)
    if (seq == 1) {
        require(a == clone_sp[k, cidx], "preexec seq 1 addr != clone stack top-8")
        pushes++
    } else {
        require(cidx == 1 && seq == 2 && a == ip, "unexpected extra preexec fault")
        require(ip >= libc_base[k] + libc_lo[k] && ip < libc_base[k] + libc_hi[k], "preexec seq 2 outside libc r-xp")
        entries++
    }
    pre_pair[k, cidx, seq] = $13 "/" $14
    next
}

FILENAME ~ /records\/target-events-p(0|1056)-w(03|46)\.tsv$/ {
    pad = $2
    arm = $4
    k = $1 SUBSEP pad SUBSEP ($3 + 0) SUBSEP arm
    cidx = $6 + 0
    seq = $7 + 0
    require(k in run && cidx == target_at[k] && seq == ++ev_seen[k], "target-events seq mismatch")
    phase = $8
    misc = $9
    cat = $11
    sec = $12
    addr = number($13)
    page = number($14)
    win = number($15)
    require(page == addr - (addr % 4096), "bad page alignment")
    require(win == addr - (addr % 65536), "bad 64KiB window alignment")
    if (seq <= pre_cnt[k, cidx]) {
        require(phase == "P" && "" ($13 "/" $18) == "" pre_pair[k, cidx, seq], "target preexec mismatch")
        next
    }
    require(phase == "E", "expected post-exec phase E")
    if (misc == "K") {
        require("" $18 == "0", "unredacted kernel IP in target-events")
    }
    if (cat ~ /^var_stack_/) {
        require(sec == "[stack]" && addr >= stk_lo[k] && addr < stk_hi[k], "var_stack outside [stack] VMA")
        ev_stack[k]++
    } else if (cat == "var_other") {
        ev_other[k]++
    } else {
        require(cat ~ /^fixed_/, "unknown category " cat)
        if (sec == "ELF") {
            require(addr >= 4194304 && addr < min_sec[arm, pad], "ELF addr out of range")
        } else {
            require(sec_known[arm, pad, sec] && addr >= lo[arm, pad, sec] && addr < hi[arm, pad, sec],
                    "fixed addr outside ELF section " sec)
        }
        ev_fixed[k]++
    }
    next
}

END {
    if (bad) exit 2
    require(img_n == 4, "expected 4 target images")
    require(sch_n == 28, "expected 28 schedule rows")
    require(blocks == 7, "expected 7 cycle blocks")
    require(uniq_copies == 16, "expected 16 persistent distinct tmpfs inodes (4 copies x 2 arms x 2 pads)")
    require(meta_copy_rows == 112, "expected 112 copy verification lines across 7 cycles")
    require(runs == 112, "expected 112 runs")
    require(children == 2912, "expected 2912 children")
    require(pushes == 2912, "expected 2912 clone stack pushes")
    require(entries == 112, "expected 112 pos-1 execve entries")
    for (k in run) {
        require(target_seen[k] == 1, "missing target in " k)
        require(sum_w[k] == run_child_sum[k], "wait4 sum != rusage child_minflt in " k)
        require(child_n[k] == run_len[k], "child count != list len in " k)
        require(clones[k] == run_len[k], "clonestack mmap count != list len in " k)
        require(ev_seen[k] == target_perf[k], "target event count != perf_total in " k)
        require((ev_fixed[k] + 0) == target_fixed[k], "target fixed count mismatch in " k)
        require((ev_stack[k] + 0) == target_var_stack[k], "target var_stack count mismatch in " k)
        require((ev_other[k] + 0) == target_var_other[k], "target var_other count mismatch in " k)
        require((ev_fixed[k] + ev_stack[k] + ev_other[k] + pre_cnt[k, target_at[k]]) == ev_seen[k],
                "target sum mismatch in " k)
        for (i = 1; i <= child_n[k]; i++) {
            require((pre_seen[k, i] + 0) == pre_cnt[k, i], "preexec count mismatch")
        }
    }
    print "CROSSCHECK_OK cycles=7 persistent_inodes=16 runs=112 children=2912 pushes=2912 pos1_entries=112"
}
