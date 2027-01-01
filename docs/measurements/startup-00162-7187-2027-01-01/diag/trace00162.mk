# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Diagnostic perf minor-faults period 1 with address/IP for 00162.c -O0
# (pads 0, 3168, 3696; all 6 frozen arms + t7s) and 00129.c -O2 check.
# One wait4 child per perf record, exact fault-child environment footprint.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
.PHONY: pad-0 pad-3168 pad-3696 after-00162 after-00129 sample

pad-0 pad-3168 pad-3696 after-00162 after-00129:
	bash diag/hold trace-$@ make --no-print-directory -sf diag/trace00162.mk sample PART=$@

sample:
	test "$$BUSTER_9700X_HELD" = 1
	test "$$(getconf PAGESIZE)" = 4096
	test "$$(cat /proc/sys/kernel/randomize_va_space)" = 2
	test "$${#PWD}" = 53
	test "$$(awk '/^Cpus_allowed_list:/{print $$2}' /proc/self/status)" = 2
	test "$$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2
	uname -srm
	perf version
	echo "cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53"
	case "$(PART)" in
	    pad-0)       arms=(t4p t4s t5p t5s t6p t6s); pads=(0);              first=0; sums=(frozen trial layout private); input=00162.c; prefix=00; pad_ptrs=2; min_ev=40;  tag=00162;;
	    pad-3168)    arms=(t4p t4s t5p t5s t6p t6s); pads=(3168);           first=0; sums=(frozen trial layout private); input=00162.c; prefix=00; pad_ptrs=2; min_ev=40;  tag=00162;;
	    pad-3696)    arms=(t4p t4s t5p t5s t6p t6s); pads=(3696);           first=0; sums=(frozen trial layout private); input=00162.c; prefix=00; pad_ptrs=2; min_ev=40;  tag=00162;;
	    after-00162) arms=(t7s);                     pads=(0 3168 3696);    first=6; sums=(frozen trial layout private t7s); input=00162.c; prefix=00; pad_ptrs=2; min_ev=40;  tag=00162;;
	    after-00129) arms=(t6s t7s);                 pads=(1584 3168 3696); first=5; sums=(frozen trial layout private t7s); input=00129.c; prefix=E2; pad_ptrs=1; min_ev=100; tag=00129;;
	    *) exit 2;;
	esac
	verify() {
	    sha256sum --quiet -c probes.sha256 -c sources.sha256
	    (cd bins; for sum in "$${sums[@]}"; do sha256sum --quiet -c "../build/$$sum.sha256"; done)
	}
	verify
	d=$$(mktemp -d /dev/shm/wf7187-units.XXXXXXXX)
	trap 'rm -f -- "$$d"/{a??c??,tmp.o,list,data,events,err}; rmdir "$$d"' EXIT
	echo "$$PWD/wavefront-inputs/c-testsuite/tests/single-exec/$$input" > "$$d/list"
	hash=$$(sha256sum "$$d/list" | cut -c1-64)
	mkdir -p trace
	for pad in "$${pads[@]}"; do
	    for i in "$${!arms[@]}"; do
	        arm=$${arms[i]}
	        log=trace/$$tag-$$arm-$$pad.log
	        test ! -e "$$log"
	        file="$$arm/p$$pad/buster-cc"
	        echo "# image $$arm $$pad $$(sha256sum "bins/$$file"|cut -c1-64) $$hash" > "$$log"
	        for c in 0 1 2 3; do
	            name=$$(printf 'a%02dc%02d' "$$((first+i))" "$$c")
	            cp --reflink=never "bins/$$file" "$$d/$$name"
	            cmp "bins/$$file" "$$d/$$name"
	        done
	    done
	    for round in {0..7}; do
	        for j in "$${!arms[@]}"; do
	            i=$$(((j+round)%$${#arms[@]}))
	            arm=$${arms[i]}
	            name=$$(printf 'a%02dc%02d' "$$((first+i))" "$$((round%4))")
	            log=trace/$$tag-$$arm-$$pad.log
	            echo "# round $$round $$name" >> "$$log"
	            perf record -q -B -e minor-faults -d -c 1 -o "$$d/data" -- \
	                env -i PATH=/usr/bin:/bin LC_ALL=C SOURCE_DATE_EPOCH=1700000000 \
	                tools/fault-child --bin "$$d/$$name" --list "$$d/list" --expect-list-sha256 "$$hash" \
	                --expect-count 1 --out "$$d/tmp.o" --prefix "$$prefix" --pad-ptrs "$$pad_ptrs" --pad-bytes 40 \
	                --verify --report-rusage >> "$$log" 2> "$$d/err"
	            cat "$$d/err" >> "$$log"
	            perf script -i "$$d/data" -F comm,pid,period,addr,ip > "$$d/events"
	            awk -v name="$$name" -v min_ev="$$min_ev" '
	                NR==FNR { if ($$1==name) pid[$$2]=1; next }
	                $$2 in pid {
	                    if (NF!=5 || $$3!=1 || ($$1!=name && $$1!="fault-child") ||
	                        $$4!~/^[0-9a-f]+$$/ || $$5!~/^[0-9a-f]+$$/) exit 1
	                    if (!n) print "# pid",$$2
	                    print ($$1==name ? "E" : "P"), (length($$4)>10 ? "D" : $$4),
	                          ($$5~/^ffff[0-9a-f]{12}$$/ ? "K" : length($$5)>10 ? "D" : $$5)
	                    n++
	                }
	                END {if(length(pid)!=1 || n<min_ev) exit 1; print "# events",n}
	            ' "$$d/events" "$$d/events" >> "$$log"
	            unlink "$$d/data"
	        done
	    done
	    for arm in "$${arms[@]}"; do
	        sha256sum "trace/$$tag-$$arm-$$pad.log"
	    done
	    rm -f -- "$$d"/a??c??
	done
	verify
	echo "Postflight hashes verified"
