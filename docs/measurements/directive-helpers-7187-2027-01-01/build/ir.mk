# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Pre-optimization LLVM IR. Supply the incremental patch to the original
# ownership probe, keep its analysis intact, then check the new C boundary.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
here := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
t4 := $(abspath $(here)../../shared-lexer-readiness-7187-2027-01-01)
old := $(abspath $(here)../../shared-lexer-7187-2027-01-01)

.PHONY: ir
ir:
	@set -euo pipefail
	(cd "$(here).." && sha256sum --quiet -c pins.sha256)
	cmp "$(old)/build/controls7195/host" "$(t4)/build/host"
	export T4="$(t4)" TRIAL="$(here)"
	sed -e 's@^record=.*@record=$$T4@' \
	    -e '/^patch .*lexer.patch"/a patch -s --fuzz=0 -p1 <"$$TRIAL/helpers.patch"' \
	    -e 's@^bash .*pack-order.*@cp "$$T4/build/release/cand.order" src/buster/app/cc.order@' \
	    -e 's@build/controls7195/host@build/host@' "$(old)/tools/source-proof" > source-proof
	bash source-proof "$(BUSTER)" ir >ir-owners.txt
	cmp ir-owners.txt "$(here)../checks/ir-owners.txt"
	grep '^lex.c' ir-owners.txt | cmp - <(grep '^lex.c' "$(t4)/checks/static/ir-owners.txt")
	for mode in cc opt; do
	    if test "$$mode" = cc; then kind=define; else kind=declare; fi
	    awk -v kind="$$kind" 'NR==FNR{need[$$1]=1;next} /^(define|declare)/{tag=$$0; sub(/^.*@/,"",tag); sub(/\(.*/,"",tag); if(tag in need){if($$1!=kind)exit 1; print}}' "$(here)shared.txt" "ir/$$mode.ll" \
	        | sed -E 's/^(declare !dbg ![0-9]+|define) //;s/ %[0-9]+//g;s/[)] #[0-9]+.*/)/' | sort >"$$mode.signatures"
	    cmp "$$mode.signatures" "$(here)../checks/signatures.txt"
	done
	echo "Verified 194 owner-only lexer functions and all 15 helper signatures."
