# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Disposable acquisition only. No decisions or continuation based on results.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
.DEFAULT_GOAL := run
.PHONY: run acquire

run:
	@test -z "$${BUSTER_9700X_HELD:-}"
	mkdir records
	for id in A{000..199} P{000..029}; do
	    bash hold "$$id" make --no-print-directory -sf measure.mk acquire ID="$$id"
	    test "$$(tail -1 "holds/$$id.log")" = exit=0
	    sha256sum "holds/$$id.log" >> records/holds.sha256
	    echo "stored $$id"
	done
	sha256sum records/holds.sha256 >COMPLETE

acquire:
	@test "$$BUSTER_9700X_HELD" = 1
	test "$$(cat /proc/sys/kernel/randomize_va_space)" = 2
	test "$$(getconf PAGESIZE)" = 4096
	test "$$(awk '/^Cpus_allowed_list:/{print $$2}' /proc/self/status)" = 2
	test "$$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2
	test "$$(printf %s "$$PWD" | wc -c)" = 53
	echo 'cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53'
	uname -srm
	getconf GNU_LIBC_VERSION
	id=$(ID)
	[[ $$id =~ ^(A[01][0-9][0-9]|P0[0-2][0-9])$$ ]]
	test ! -e "records/$$id"
	mkdir raw
	verify_stage() {
	    sha256sum --quiet -c controller.sha256 -c metadata.sha256 -c fixed.sha256 -c probes.sha256 -c sources.sha256
	    (cd bins && sha256sum --quiet -c ../images.sha256)
	    (cd lists && sha256sum --quiet -c ../lists.sha256)
	    for alias in slot0000001 slot0000002; do
	        test "$$(readlink "wavefront-inputs/c-testsuite/tests/$$alias")" = single-exec
	    done
	}
	verify_stage
	sha256sum controller.sha256
	if [[ $$id == A000 ]]; then
	    mkdir checks
	    bash tools/places-script tools/places checks bins t7s:cc t7s:shared
	    (cd bins && stat -c '%n %d %i %h' */p*/buster-cc) >checks/origins.tsv
	    awk 'NF!=4 || $$4!=1 || seen[$$2,$$3]++ {exit 1} END{if(NR!=56)exit 1}' checks/origins.tsv
	fi
	(cd checks && sha256sum --quiet -c ../build/places.sha256)
	sha256sum checks/{t7s-O0.places,t7s-O2.places,origins.tsv}
	if [[ $$id == A* ]]; then
	    tools/capture 0
	else
	    tools/position "$${id#P}"
	fi
	verify_stage
	echo 'Postflight hashes verified'
	mv -T raw "records/$$id"
	sha256sum records/"$$id"/*.log
