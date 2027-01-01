# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# No network, perf, measurement host or Buster binaries needed for replay.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
export LC_ALL := C
.DEFAULT_GOAL := replay
root := $(CURDIR)
parent := $(abspath ..)
prior := $(parent)/startup-00162-7187-2027-01-01
aa := $(parent)/startup-aa-7187-2027-01-01
flags := -std=c17 -O2 -Wall -Wextra -Werror $(CFLAGS)
tables := blocks case-risk contrasts paired ranks rates
extra := clean-case-risk exceptions effects histogram measured measured-blocks measured-risk orders positions
.PHONY: replay inventory analyze

inventory:
	@find . -type f ! -path ./SHA256SUMS -printf '%P\n' | sort | cmp - <(cut -c67- SHA256SUMS)
	sha256sum --quiet -c SHA256SUMS

replay: inventory analyze
	@$(MAKE) --no-print-directory -s -C trace replay
	cat tables/{effects,rates,measured-risk}.tsv

analyze:
	@tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	(cd "$(parent)" && sha256sum --quiet -c "$(root)/history.sha256")
	(cd "$(aa)" && sha256sum --quiet -c SHA256SUMS)
	cd "$$tmp"
	$(MAKE) --no-print-directory -sf "$(root)/stage.mk" metadata
	cp "$(root)/freeze/controller.sha256" .
	for path in "$(root)"/freeze/*.sha256; do cmp "$$path" "$${path##*/}"; done
	sha256sum metadata.sha256 | cmp - <(head -1 controller.sha256)
	grep '  tools/position$$' "$(root)/freeze/toolchain.txt" | cmp - <(tail -1 controller.sha256)
	head -n -1 "$(aa)/build/toolchain.txt" | cmp - <(head -n -1 "$(root)/freeze/toolchain.txt")
	for path in "$(root)"/lists/*; do cmp "$$path" "lists/$${path##*/}"; done
	(cd "$(root)"/lists && sha256sum --quiet -c "$$tmp/lists.sha256")
	(cd "$(root)"/checks && sha256sum --quiet -c "$$tmp/build/places.sha256")
	awk 'NF!=4 || $$2+0<=0 || $$3+0<=0 || $$4!=1 || seen[$$2,$$3]++ {exit 1}
	    {print $$1} END{if(NR!=56)exit 1}' "$(root)/checks/origins.tsv" | cmp - <(cut -c67- images.sha256)
	cp -R "$(root)"/{records,checks,holds,COMPLETE,run.log,queue} .
	for id in A{000..199} P{000..029}; do
	    if [[ ! -e queue/$$id.outer ]]; then touch "queue/$$id.outer"; fi
	    echo "stored $$id"
	done | cmp - run.log
	sha256sum queue/*.outer | cmp - queue/streams.sha256
	sha256sum holds/*.log | cmp - records/holds.sha256
	sha256sum records/holds.sha256 | cmp - COMPLETE
	find records -name '*.xz' -exec xz -T1 -d {} +
	test "$$(find records -name '*.log' | wc -l)" = 1090
	$(MAKE) --no-print-directory -sf "$(root)/audit.mk" holds-check
	patch -s --fuzz=0 -o read.base "$(prior)/decide.c" <"$(aa)/reader.patch"
	sed 's/100 \* 140 + 30/200 * 140 + 30/' read.base >read.original
	patch -s --fuzz=0 -o read.inc read.original <"$(root)/exceptions.patch"
	$(CC) $(flags) -I. -I"$(prior)" "$(root)/offline.c" -lm -o analyze
	./analyze holdout "$(parent)"
	$(MAKE) --no-print-directory -sf "$(root)/audit.mk" ranks-check
	mkdir archive
	(cd archive
	 $(MAKE) --no-print-directory -sf "$(aa)/prepare.mk" metadata
	 mkdir records
	 cp -R "$(aa)"/records/A* records/
	 find records -name '*.xz' -exec xz -T1 -d {} +
	 ../analyze archive
	 awk 'NR>1{print $$1,$$2,$$7}' blocks.tsv | cmp - <(awk 'NR>1{print $$1,$$5,$$7}' "$(aa)/tables/blocks.tsv"))
	compare_tables() {
	    local subset=$$1
	    shift
	    for name; do
	        cmp "$$subset/$$name.tsv" "$(root)/tables/$$subset/$$name.tsv"
	    done
	}
	compare_tables . $(tables) $(extra)
	$(MAKE) --no-print-directory -sf "$(root)/touch/replay.mk" replay root="$(root)"
	awk -f "$(root)/diagnostics.awk" records/A*/*.log touch/records/T*/*.log
	compare_tables . noise transfer
	$(MAKE) --no-print-directory -sf "$(root)/gap/gap.mk" replay root="$(root)"
	compare_tables archive $(tables)
	$(MAKE) --no-print-directory -sf "$(root)/audit.mk" damage parent="$(parent)"
