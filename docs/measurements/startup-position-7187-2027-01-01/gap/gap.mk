# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# A separate single-file diagnostic of the constant wait4/perf gap.
# Retain the usual wait4 receipt and all child events. Redact high addresses.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
.PHONY: run capture replay

run:
	@test -z "$${BUSTER_9700X_HELD:-}"
	bash hold G000 make --no-print-directory -sf gap/gap.mk capture
	test "$$(tail -1 holds/G000.log)" = exit=0
	mv holds/G000.log queue/G000.outer gap/

capture:
	@test "$$BUSTER_9700X_HELD" = 1
	test "$$(cat /proc/sys/kernel/randomize_va_space)" = 2
	test "$$(getconf PAGESIZE)" = 4096
	test "$$(awk '/^Cpus_allowed_list:/{print $$2}' /proc/self/status)" = 2
	test "$$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2
	test "$${#PWD}" = 53
	echo 'cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53'
	uname -srm
	perf version
	sha256sum --quiet -c controller.sha256 -c metadata.sha256 -c probes.sha256 -c sources.sha256
	(cd bins; sha256sum --quiet -c ../build/candidate.sha256)
	(cd lists; sha256sum --quiet -c ../lists.sha256)
	sha256sum gap/gap.mk controller.sha256 tools/fault-child lists/s0-0 bins/t7s/p0/buster-cc
	mkdir gap/events
	d=$$(mktemp -d /dev/shm/wf7187-units.XXXXXXXX)
	trap 'rm -f -- "$$d"/{a00c00,tmp.o,data,script,stats,err}; rmdir "$$d"' EXIT
	cp --reflink=never bins/t7s/p0/buster-cc "$$d/a00c00"
	cmp bins/t7s/p0/buster-cc "$$d/a00c00"
	stat -c '%n %i %h' "$$d/a00c00"
	hash=$$(sha256sum lists/s0-0 | cut -c1-64)
	# 292 bytes before padding. At 4088 or 8184 the bytes plus the
	# initial eight-byte displacement exactly fill one or two pages.
	for r in 0 1 2 3; do
	    seq=(40 3796 3797 4136 7892 7893 8232)
	    if ((r%2)); then seq=(8232 7893 7892 4136 3797 3796 40); fi
	    for extra in "$${seq[@]}"; do
	        dest=gap/events/$$r-$$extra.log
	        perf record -q -B --no-buildid-cache -m 16M -e minor-faults -d -c 1 -o "$$d/data" -- \
	            env -i PATH=/usr/bin:/bin LC_ALL=C SOURCE_DATE_EPOCH=1700000000 \
	            tools/fault-child --bin "$$d/a00c00" --list "$$PWD/lists/s0-0" --expect-list-sha256 "$$hash" \
	            --expect-count 1 --out "$$d/tmp.o" --prefix 00 --pad-ptrs 2 --pad-bytes "$$extra" \
	            --verify --report-rusage > "$$dest" 2> "$$d/err"
	        cat "$$d/err" >> "$$dest"
	        perf report -D -i "$$d/data" 2>/dev/null | tail -30 >"$$d/stats"
	        awk '/TOTAL events:/{n++} /LOST.*events:/ && $$NF+0!=0 {bad=1}
	             END{if(!n||bad)exit 2; print "lost 0"}' "$$d/stats" >>"$$dest"
	        perf script -i "$$d/data" -F comm,pid,period,addr,ip >"$$d/script"
	        awk 'NR==FNR{if($$1=="a00c00")pid[$$2]=1;next}
	             $$2 in pid {
	                 if(NF!=5 || $$3!=1 || ($$1!="a00c00" && $$1!="fault-child") ||
	                    $$4!~/^[0-9a-f]+$$/ || $$5!~/^[0-9a-f]+$$/) exit 2
	                 if(!n++)print "pid",$$2
	                 print ($$1=="a00c00"?"image":"launcher"), (length($$4)>10?"high":$$4),
	                       (length($$5)>10?"high":$$5)
	             }
	             END{if(length(pid)!=1 || n<70)exit 2}
	        ' "$$d/script" "$$d/script" >>"$$dest"
	        unlink "$$d/data"
	        sha256sum "$$dest"
	    done
	done
	cmp bins/t7s/p0/buster-cc "$$d/a00c00"
	sha256sum --quiet -c controller.sha256 -c metadata.sha256 -c probes.sha256 -c sources.sha256
	echo "Postflight hashes verified"

replay:
	@cd "$(root)"
	grep -Fx 'cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53' gap/G000.log
	grep -Fx 'Linux 6.18.50-2-lts x86_64' gap/G000.log
	grep -F '9700X 8-Core Processor' gap/G000.log
	grep -Fx 'Postflight hashes verified' gap/G000.log
	test "$$(tail -1 gap/G000.log)" = exit=0
	{ sha256sum gap/gap.mk; (cd freeze && sha256sum controller.sha256)
	  grep '  tools/fault-child$$' freeze/toolchain.txt
	  sha256sum lists/s0-0
	  grep '  t7s/p0/' freeze/images.sha256 | sed 's@  t7s/@  bins/t7s/@'
	} | cmp - <(grep -E '^[0-9a-f]{64}  ' gap/G000.log | head -5)
	sha256sum gap/events/*.log | cmp - <(grep '  gap/events/' gap/G000.log | sort -k2)
	awk -v hash="$$(sha256sum lists/s0-0|cut -c1-64)" -f gap/check.awk gap/events/*.log | cmp - tables/gap.tsv
