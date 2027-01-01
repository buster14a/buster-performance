# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Optional independent extraction of the four historical cells. The partial
# checkout must contain the Trial 4 directory, but none of its archived data.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
record := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
gitdir := $(abspath $(record)../../..)
path := docs/measurements/shared-lexer-readiness-7187-2027-01-01
t4 := $(gitdir)/$(path)
revision := 55ec31c202aefcec0c5e21cb3bbf17e3604b4ece

.PHONY: history
history:
	@tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	cd "$(record)"
	sha256sum --quiet -c pins.sha256
	cd "$$tmp"
	if ! git -C "$(gitdir)" cat-file -e "$(revision)^{commit}" 2>/dev/null; then
	    git -C "$(gitdir)" fetch --no-tags --filter=blob:none --depth=1 origin "$(revision)"
	fi
	for level in 0 2; do
	    for pad in 0 528 1056 1584 2112 2640 3168 3696; do
	        target="units/O$$level-p$$pad/units.tsv"
	        mkdir -p "$$(dirname "$$target")"
	        read -r bytes blob commit < <(awk -v path="$$target" '$$1==path{print $$2,$$3,$$4}' "$(t4)/ARCHIVED.tsv")
	        test "$$commit" = "$(revision)"
	        git -C "$(gitdir)" show "$$commit:$(path)/$$target" > "$$target"
	        test "$$(git hash-object "$$target")" = "$$blob"
	        test "$$(wc -c <"$$target")" = "$$bytes"
	        grep -F "  $$target" "$(t4)/RAW.sha256" | sha256sum --quiet -c -
	    done
	done
	$(CC) -std=c17 -O2 -Wall -Wextra -Werror "$(t4)/tools/stability.c" -o stability
	./stability > stability.tsv
	cmp stability.tsv "$(t4)/tables/stability.tsv"
	sha256sum stability.tsv
	awk -F '\t' 'NR==1 || $$1==2 && $$9==28' stability.tsv | cmp "$(record)prior.tsv" -
	echo 'Reproduced 3,520 matched file-placement rows and all four selected cases from 16 raw streams.'
