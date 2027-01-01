# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use from the private 9700X stage. The pinned hold wrapper is installed
# by prepare.mk. The reader's status 1 is a measured miss. All other errors
# invalidate the recording and cannot advance to another block.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
inputs := wavefront-inputs/c-testsuite/tests/single-exec
prefix ?= $(CURDIR)

.PHONY: lists verify acquire focus all-files
lists:
	mkdir lists
	for pad in 1584 3168 3696; do
	    awk -v pad="$$pad" -v dir="$(prefix)/$(inputs)/" '$$1==2 && $$2==pad && $$9==28 {print dir $$3}' prior.tsv > "lists/first-$$pad"
	done
	printf '$(prefix)/$(inputs)/%05d.c\n' {1..220} >lists/ctest220
	printf '%s/int.c\n' "$(prefix)" >lists/tiny
	(cd lists && sha256sum first-1584 first-3168 first-3696 ctest220 tiny) >lists.sha256

verify:
	test -n "$$BUSTER_9700X_HELD"
	test "$$(cat /proc/sys/kernel/randomize_va_space)" = 2
	test "$$(getconf PAGESIZE)" = 4096
	test "$$(awk '/^Cpus_allowed_list:/{print $$2}' /proc/self/status)" = 2
	test "$$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2
	test "$$(printf %s "$$PWD" | wc -c)" = 53
	echo "cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53"
	uname -srm
	getconf GNU_LIBC_VERSION
	sha256sum --quiet -c probes.sha256 -c sources.sha256 -c controller.sha256
	(cd bins && sha256sum --quiet -c ../build/frozen.sha256 -c ../build/trial.sha256)
	echo 'Verified 32 images, 221 inputs, two probes and the controller'

acquire: verify
	if test "$(BLOCK)" = 0; then
	    $(MAKE) --no-print-directory -sf measure.mk lists prefix="$(CURDIR)"
	    bash tools/places-script tools/places checks bins t4p:cc t4p:embed t4s:cc t4s:shared t5p:cc t5p:embed t5s:cc t5s:shared
	fi
	(cd lists && sha256sum --quiet -c ../lists.sha256)
	tools/capture "$(BLOCK)"
	(cd lists && sha256sum --quiet -c ../lists.sha256)
	sha256sum --quiet -c sources.sha256 -c probes.sha256 -c controller.sha256
	(cd bins && sha256sum --quiet -c ../build/frozen.sha256 -c ../build/trial.sha256)
	echo 'Postflight hashes verified'

focus all-files:
	mkdir -p raw checks
	if test "$@" = focus; then
	    blocks=0
	    test ! -e results.tsv
	else
	    test "$$(wc -l <results.tsv)" = 5
	    tools/decide 0 > checks/review.tsv
	    cmp checks/review.tsv results.tsv
	    blocks=$$(seq 1 16)
	fi
	for b in $$blocks; do
	    test ! -e STOP
	    name=$$(printf 'block-%02d' "$$b")
	    bash tools/hold "$$name" make --no-print-directory -sf measure.mk acquire BLOCK="$$b"
	    rc=0
	    tools/decide "$$b" > "checks/$$name.tsv" || rc=$$?
	    test "$$rc" = 0 || test "$$rc" = 1 || exit "$$rc"
	    if test "$$b" = 0; then cp "checks/$$name.tsv" results.tsv; else tail -n +2 "checks/$$name.tsv" >> results.tsv; fi
	    if test "$$rc" = 1; then
	        echo "STOP $$name" | tee STOP
	        exit 0
	    fi
	    echo "PASS $$name"
	done
