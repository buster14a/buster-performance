# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Offline only. All writes, including the damage tests, go to scratch.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
export LC_ALL := C
.DEFAULT_GOAL := replay
root := $(CURDIR)
prior := $(root)/../startup-00162-7187-2027-01-01
flags := -std=c17 -O2 -Wall -Wextra -Werror $(CFLAGS)
.PHONY: replay inventory

inventory:
	@find . -type f ! -path ./SHA256SUMS -printf '%P\n' | sort | cmp - <(cut -c67- SHA256SUMS)
	sha256sum --quiet -c SHA256SUMS
	(cd "$(prior)" && sha256sum --quiet -c "$(root)/pins.sha256")
	cmp build/before.sha256 build/after.sha256
	test "$$(wc -l <build/before.sha256)" = 24
	{ sha256sum build/{before,after}.sha256 | sed 's@  build/@  t7s/@'; cat "$(prior)/build/candidate.sha256"; } | cmp - build/link.sha256

replay: inventory
	@tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	cd "$$tmp"
	$(MAKE) --no-print-directory -sf "$(root)/prepare.mk" metadata
	cp "$(root)/freeze/controller.sha256" .
	for path in "$(root)"/freeze/*.sha256; do cmp "$$path" "$${path##*/}"; done
	sha256sum metadata.sha256 | cmp - <(head -1 controller.sha256)
	grep '  tools/position$$' "$(root)/build/toolchain.txt" | cmp - <(tail -1 controller.sha256)
	for path in "$(root)"/lists/*; do cmp "$$path" "lists/$${path##*/}"; done
	(cd "$(root)"/lists && sha256sum --quiet -c "$$tmp/lists.sha256")
	(cd "$(root)"/checks && sha256sum --quiet -c "$$tmp/build/places.sha256")
	awk 'NF!=4 || $$2+0<=0 || $$3+0<=0 || $$4!=1 || seen[$$2,$$3]++ {exit 1}
	    {print $$1} END{if(NR!=56)exit 1}' "$(root)/checks/origins.tsv" | cmp - <(cut -c67- images.sha256)
	cp -R "$(root)"/{records,checks,holds,COMPLETE,run.log,queue} .
	for id in A{000..099} P{000..029}; do
	    if [[ ! -e queue/$$id.outer ]]; then touch "queue/$$id.outer"; fi
	    echo "stored $$id"
	done | cmp - run.log
	sha256sum queue/*.outer | cmp - queue/streams.sha256
	sha256sum holds/*.log | cmp - records/holds.sha256
	sha256sum records/holds.sha256 | cmp - COMPLETE
	find records -name '*.xz' -exec xz -T1 -d {} +
	test "$$(find records -name '*.log' | wc -l)" = 590
	$(MAKE) --no-print-directory -sf "$(root)/audit.mk" holds-check
	patch -s --fuzz=0 -o read.inc "$(prior)/decide.c" <"$(root)/reader.patch"
	$(CC) $(flags) -I. -I"$(prior)" "$(root)/analyze.c" -lm -o analyze
	./analyze
	for table in "$(root)"/tables/*.tsv; do cmp "$$table" "$${table##*/}"; done
	$(MAKE) --no-print-directory -sf "$(root)/audit.mk" ranks-check damage
	cat "$(root)/tables/"{rates,effects}.tsv
