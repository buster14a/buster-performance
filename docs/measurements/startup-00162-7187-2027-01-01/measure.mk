# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Fresh 9700X stage only. Each block contains complete interleaved rounds.
# A measured loss is recorded in STOP. Any capture or receipt error is fatal.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
.DEFAULT_GOAL := run
.PHONY: run acquire verify

run:
	@test ! -e STOP && test ! -e PASS || exit 2
	mkdir raw checks
	for block in 0 1; do
	    name=block-0$$block
	    bash tools/hold "$$name" make --no-print-directory -sf measure.mk acquire BLOCK="$$block"
	    cat "checks/$$name.verdict"
	    if test -e STOP; then cmp STOP "checks/$$name.verdict"; exit 0; fi
	    grep -Fxq "PASS $$name" "checks/$$name.verdict"
	done
	echo 'PASS 5 slice and 350 focus' >PASS

verify:
	@test "$$BUSTER_9700X_HELD" = 1
	test "$$(cat /proc/sys/kernel/randomize_va_space)" = 2
	test "$$(getconf PAGESIZE)" = 4096
	test "$$(awk '/^Cpus_allowed_list:/{print $$2}' /proc/self/status)" = 2
	test "$$(cat /sys/devices/system/cpu/cpu2/topology/thread_siblings_list)" = 2
	test "$$(printf %s "$$PWD" | wc -c)" = 53
	echo 'cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53'
	uname -srm
	getconf GNU_LIBC_VERSION
	sha256sum --quiet -c controller.sha256 -c probes.sha256 -c sources.sha256
	(cd bins && sha256sum --quiet -c ../build/frozen.sha256 -c ../build/trial.sha256 -c ../build/layout.sha256 -c ../build/private.sha256 -c ../build/candidate.sha256)
	echo 'Verified 56 images, 221 inputs, two probes and the controller'

acquire: verify
	@test ! -e STOP && test ! -e PASS || exit 2
	b=$(BLOCK)
	[[ $$b == 0 || $$b == 1 ]]
	id=$$(printf '%02d' "$$b")
	base=checks/block-$$id
	test ! -e "$$base.tsv"
	if [[ $$b == 0 ]]; then
	    test ! -e checks/block-01.tsv
	    $(MAKE) --no-print-directory -sf selection.mk census | cmp conditional.tsv -
	    $(MAKE) --no-print-directory -sf selection.mk lists prefix="$(CURDIR)"
	    cmp lists.sha256 planned.sha256
	    bash tools/places-script tools/places checks bins t4p:cc t4p:embed t4s:cc t4s:shared t5p:cc t5p:embed \
	        t5s:cc t5s:shared t6p:cc t6p:embed t6s:cc t6s:shared t7s:cc t7s:shared
	    (cd checks && sha256sum --quiet -c ../build/places.sha256)
	    sha256sum controller.sha256 lists.sha256 sources.sha256 probes.sha256 build/*.sha256 checks/*.places >checks/hardware.sha256
	else
	    prev=$$(printf 'block-%02d' "$$((b-1))")
	    grep -Fxq "PASS $$prev" "checks/$$prev.verdict"
	    sha256sum --quiet -c "checks/$$prev.sha256"
	    tools/decide 0 | cmp - checks/block-00.tsv
	fi
	sha256sum --quiet -c checks/hardware.sha256
	(cd lists && sha256sum --quiet -c ../lists.sha256)
	sha256sum controller.sha256 lists.sha256
	tools/capture "$$b"
	(cd lists && sha256sum --quiet -c ../lists.sha256)
	sha256sum --quiet -c checks/hardware.sha256 -c controller.sha256 -c probes.sha256 -c sources.sha256
	(cd bins && sha256sum --quiet -c ../build/frozen.sha256 -c ../build/trial.sha256 -c ../build/layout.sha256 -c ../build/private.sha256 -c ../build/candidate.sha256)
	echo 'Postflight hashes verified'
	rc=0
	tools/decide "$$b" > "$$base.tsv" || rc=$$?
	[[ $$rc == 0 || $$rc == 1 ]] || exit "$$rc"
	expected=6
	if [[ $$b == 1 ]]; then expected=351; fi
	test "$$(wc -l < "$$base.tsv")" = "$$expected"
	if [[ $$rc == 1 ]]; then
	    echo "STOP block-$$id" | tee STOP "$$base.verdict"
	else
	    echo "PASS block-$$id" | tee "$$base.verdict"
	fi
	sha256sum raw/"$$id"-*.log "$$base.tsv" "$$base.verdict" | tee "$$base.sha256"
