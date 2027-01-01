# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Called in the same scratch directory as the holdout reader.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
export LC_ALL := C
.DEFAULT_GOAL := replay
here := $(root)/touch
prior := $(root)/../startup-00162-7187-2027-01-01
flags := -std=c17 -O2 -Wall -Wextra -Werror $(CFLAGS)
.PHONY: replay verify compute damage

verify:
	@cp -R "$(here)" .
	(cd touch
	 for id in T{000..011}; do
	     if [[ ! -e queue/$$id.outer ]]; then touch "queue/$$id.outer"; fi
	     echo "stored $$id"
	 done | cmp - run.log
	 sha256sum queue/*.outer | cmp - queue/streams.sha256
	 sha256sum holds/*.log | cmp - records/holds.sha256
	 sha256sum records/holds.sha256 | cmp - COMPLETE
	 find records -name '*.xz' -exec xz -T1 -d {} +
	 test "$$(find records -name '*.log' | wc -l)" = 36)
	grep '  touch/' touch/freeze.sha256 | sha256sum --quiet -c -
	mkdir patch-check
	(cd patch-check
	 cp "$(root)/position.c" "$(prior)"/{capture.c,screen.h} .
	 cp "$(root)"/../shared-lexer-7187-2027-01-01/tools/reference/*.c .
	 for part in adapt tiny; do
	     patch -sp1 --fuzz=0 <"$(root)/../shared-lexer-7187-2027-01-01/tools/$$part.patch"
	 done
	 cp wf_c_launch_timed.c fault-child.c
	 patch -s --fuzz=0 fault-child.c <"$(root)/../shared-lexer-7187-2027-01-01/tools/child.patch"
	 grep '  fault-child.c$$' "$(root)/freeze/toolchain.txt" | sha256sum --quiet -c -
	 patch -sp1 --fuzz=0 <../touch/probe.patch
	 sha256sum --quiet -c ../touch/sources.sha256)
	awk '
	    function require(ok){if(!ok){print FILENAME,FNR,"bad receipt" >"/dev/stderr";exit 2}}
	    FNR==1 {require(!b || ended);id=sprintf("T%03d", b++);require(FILENAME=="touch/holds/"id".log");ended=0}
	    FNR==1 || FNR==30 {require($$0 ~ /^2027-01-01T.*\+00:00$$/ && $$0>last);last=$$0}
	    FNR==13 {require($$2=="codex-7187-6b382279:")}
	    FNR==14 {require($$0=="command make --no-print-directory -sf touch/run.mk acquire ID="id)}
	    FNR==15 {require($$0~/AMD Ryzen 7 9700X 8-Core Processor$$/)}
	    FNR==16 {require($$0=="0-9,11-15")}
	    FNR==17 {require($$0=="cpu=2 siblings=2 aslr=2 page=4096 stage_bytes=53")}
	    FNR==18 {require($$0=="Linux 6.18.50-2-lts x86_64")}
	    FNR==19 {require($$0=="glibc 2.44")}
	    FNR==26 {require($$0=="Postflight hashes verified")}
	    FNR==42 {require($$0=="exit=0");ended=1}
	    FNR>42 {require(0)}
	    END {require(b==12 && ended)}
	' touch/holds/*.log
	for id in T{000..011}; do
	    sha256sum controller.sha256 touch/freeze.sha256
	    echo "02c8c3d06180beee9c7d0392aa85736c7d19f274a81e7f8f0b3d9e28e0641524  /usr/lib/libc.so.6"
	    echo "recorded 2xF+B+L at O0 pad 0, 3864 children"
	    echo "recorded 2xF+B+L at O0 pad 3168, 4200 children"
	    echo "recorded 2xF+B+L at O0 pad 3696, 4704 children"
	    sha256sum touch/records/"$$id"/*.log
	done | cmp - <(awk '/^[0-9a-f]+  / || /^recorded /' touch/holds/*.log)
	echo "Verified 12 paired launcher holds and 36 streams."

compute: verify
	@sed '/^static void launch/i #include "parent.h"
	    /int bytes = level/i\    observe_parent(r);
	' read.inc >read_touch.inc
	$(CC) $(flags) -I. -Itouch -I"$(prior)" touch/analyze.c -lm -o read-touch
	./read-touch

damage: compute
	@for expr in '0,/PARENT/{s/PARENT addopen/PARENT execve/;}' 's/offset=3584/offset=1111/' 's/byte=243/byte=0/' 's/^# list B/# list L/' '$$d'; do
	    file=touch/records/T000/position-0.log
	    cp "$$file" original
	    sed -i "$$expr" "$$file"
	    ! cmp -s original "$$file" || exit 1
	    dir=$$(mktemp -d "$$PWD/check.XXXXXX")
	    rc=0
	    (cd "$$dir"; ln -s ../{touch,build,lists.sha256} .; ../read-touch 2>err) || rc=$$?
	    test "$$rc" = 2 && grep -q '^invalid screen:' "$$dir/err" || exit 1
	    mv original "$$file"
	done
	echo 'Rejected five damaged parent-read streams.'

replay: damage
	@for name in touch-sums touch-effects parent; do cmp "$$name.tsv" "$(root)/tables/$$name.tsv"; done
	cat parent.tsv
