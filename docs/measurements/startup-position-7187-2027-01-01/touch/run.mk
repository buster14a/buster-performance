# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Parent-only read, separate from the pinned untraced acquisition.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
.PHONY: run acquire

run:
	@test -z "$${BUSTER_9700X_HELD:-}"
	sha256sum --quiet -c COMPLETE
	test "$$(wc -l <records/holds.sha256)" = 230
	mkdir touch/{records,holds,queue}
	for id in T{000..011}; do
	    bash hold "$$id" make --no-print-directory -sf touch/run.mk acquire ID="$$id"
	    test "$$(tail -1 "holds/$$id.log")" = exit=0
	    mv "holds/$$id.log" touch/holds/
	    mv "queue/$$id.outer" touch/queue/
	    (cd touch && sha256sum "holds/$$id.log" >> records/holds.sha256)
	    echo "stored $$id"
	done
	cd touch
	sha256sum records/holds.sha256 >COMPLETE

acquire:
	@test "$$BUSTER_9700X_HELD" = 1
	test "$$(cat /proc/sys/kernel/randomize_va_space)" = 2
	test "$$(getconf PAGESIZE)" = 4096
	test "$$(awk '/^Cpus_allowed_list:/{print $$2}' /proc/self/status)" = 2
	test "$$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2
	test "$${#PWD}" = 53
	echo 'cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53'
	uname -srm
	getconf GNU_LIBC_VERSION
	id=$(ID)
	[[ $$id =~ ^T0(0[0-9]|1[01])$$ ]]
	test ! -e "touch/records/$$id"
	mkdir raw
	verify() {
	    sha256sum --quiet -c controller.sha256 -c metadata.sha256 -c fixed.sha256 -c probes.sha256 -c sources.sha256 -c touch/freeze.sha256
	    test tools/prime-child -ef tools/other-child
	    (cd bins && sha256sum --quiet -c ../images.sha256)
	    (cd lists && sha256sum --quiet -c ../lists.sha256)
	    (cd checks && sha256sum --quiet -c ../build/places.sha256)
	    for alias in slot0000001 slot0000002; do
	        test "$$(readlink "wavefront-inputs/c-testsuite/tests/$$alias")" = single-exec
	    done
	}
	verify
	sha256sum controller.sha256 touch/freeze.sha256 /usr/lib/libc.so.6
	tools/paired "$${id#T}"
	verify
	echo 'Postflight hashes verified'
	mv -T raw "touch/records/$$id"
	sha256sum touch/records/"$$id"/*.log
