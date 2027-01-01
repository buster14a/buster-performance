# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use the published reader for the original schedule and both confidence
# intervals. Apply the adaptation only to the campaign-specific checks.
SHELL := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
prior := ec0f610c085ef6f26819c38a52e184e24d068fb3
prior_path := docs/measurements/shared-lexer-7187-2027-01-01
here := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
old := $(here)../shared-lexer-7187-2027-01-01
parts := 1,51p;57,60p;62,64p;274,295p;313,316p;476,687p;707,780p;978,995p
pads := 0 528 1056 1584 2112 2640 3168 3696

.PHONY: replay read packed paired originals instruments inputs
replay:
	sha256sum --quiet -c SHA256SUMS
	@if test -f ARCHIVED.tsv; then bash tools/restore; else $(MAKE) --no-print-directory read OUT="$$(mktemp -d)"; fi

read:
	test -n "$(OUT)"
	cd "$(old)" && sha256sum --quiet -c SHA256SUMS
	sha256sum --quiet -c tools/reader.sha256
	mkdir "$(OUT)/delta"
	$(MAKE) --no-print-directory -C "$(OUT)/delta" -f "$(here)Makefile" from-packed
	sed -n '$(parts)' "$(old)/tools/recheck.py" > "$(OUT)/recheck.py"
	echo "54a0f83e7efd4de8c11215283e122831015d6899585fca458329b3be66a3b399  $(OUT)/recheck.py" | sha256sum --quiet -c -
	patch --fuzz=0 -s "$(OUT)/recheck.py" < tools/reader.patch
	sed -n '84,95p;99,101p;115,124p;181,186p;199,212p;228,234p;240,255p;261,272p' "$(old)/tools/recheck.py" > "$(OUT)/receipts.py"
	echo "44fb0f426ad1ca85b2743778d34dfd757941a746d8d0bd9583b5258841375e8b  $(OUT)/receipts.py" | sha256sum --quiet -c -
	patch --fuzz=0 -s "$(OUT)/receipts.py" < tools/receipts.patch
	cat "$(OUT)/receipts.py" >> "$(OUT)/recheck.py"
	sed -n '296,312p;317,407p;785,826p' "$(old)/tools/recheck.py" > "$(OUT)/counters.py"
	echo "3d84171f362b4dfe6cfbe96757b94650f56b2dde8942feead3d656da581d834f  $(OUT)/counters.py" | sha256sum --quiet -c -
	patch --fuzz=0 -s "$(OUT)/counters.py" < tools/counters.patch
	cat "$(OUT)/counters.py" >> "$(OUT)/recheck.py"
	PYTHONPATH="$(old)/tools" python3 -B "$(OUT)/recheck.py" "$(OUT)/tables" | tee "$(OUT)/verified.txt"
	$(CC) -std=c17 -O2 -Wall -Wextra -Werror tools/startup.c -o "$(OUT)/startup" -lm
	"$(OUT)/startup" < "$(OUT)/tables/tiny-cells.tsv" > "$(OUT)/tables/startup.tsv"
	$(CC) -std=c17 -O2 -Wall -Wextra -Werror tools/screen.c -o "$(OUT)/screen"
	"$(OUT)/screen" > "$(OUT)/tables/screen.tsv"
	$(CC) -std=c17 -O2 -Wall -Wextra -Werror tools/tails.c -o "$(OUT)/tails"
	"$(OUT)/tails" > "$(OUT)/tables/tails.tsv"
	$(CC) -std=c17 -O2 -Wall -Wextra -Werror tools/stability.c -o "$(OUT)/stability"
	"$(OUT)/stability" > "$(OUT)/tables/stability.tsv"
	mkdir "$(OUT)/worksets"
	$(MAKE) --no-print-directory -f successor/Makefile read OUT="$(OUT)/worksets"
	$(CC) -std=c17 -O2 -Wall -Wextra -Werror tools/decide.c -o "$(OUT)/decide"
	"$(OUT)/decide" comparisons.tsv "$(OUT)/tables" > "$(OUT)/tables/qualification.tsv"
	cmp verified.txt "$(OUT)/verified.txt"
	diff -ru tables "$(OUT)/tables"
	if test "$(NEGATIVE)" = 1; then \
	    cp "$(old)/tools/negative.py" "$(OUT)/negative.py"; \
	    patch --fuzz=0 -s "$(OUT)/negative.py" <tools/negative.patch; \
	    PYTHONPATH="$(old)/tools" python3 -B "$(OUT)/negative.py" "$(OUT)/recheck.py" | tee "$(OUT)/negative.log"; \
	    cmp checks/negative.log "$(OUT)/negative.log"; \
	fi
	if test "$(REQUIRE_PASS)" = 1; then "$(OUT)/decide" comparisons.tsv "$(OUT)/tables" --require-pass; fi
	if test -n "$(STOCK)"; then mkdir "$(OUT)/pilot-check"; $(MAKE) --no-print-directory -C "$(OUT)/pilot-check" -f "$(here)pilots/Makefile" STOCK="$(STOCK)" replay; fi
	@echo "All recorded tables reproduced. Inspect tables/startup.tsv for strict per-placement decisions."

# Invoke in an empty build directory with make -f /path/to/this/Makefile.
# Each target is a separate build, with an absolute BUSTER checkout as input.
packed:
	test -n "$(BUSTER)" && test ! -e lab
	(cd "$(old)" && sha256sum --quiet -c SHA256SUMS)
	bash "$(old)/build/rebuild" "$(BUSTER)" "$(CURDIR)/lab"
	bash "$(old)/build/verify-release" lab
	(cd lab && sha256sum -c "$(here)build/packed.sha256")
	(cd lab && grep '  packed/p0/ordinary$$' "$(old)/build/packed-objects.sha256" | sha256sum -c -)
	(cd lab && sha256sum packed/p*/{cc,optimizer}.o packed/p0/ordinary > packed-objects.sha256)

paired:
	(cd lab && sha256sum --quiet -c "$(here)build/packed.sha256" && sha256sum --quiet -c packed-objects.sha256)
	cp -a "$(old)"/build/{isolated.ld,pack-order,lean-profiles,lean-profiles.sha256} lab/
	cp -a "$(old)/build/controls7195" lab/build
	mkdir lab/src-packed
	cp -a lab/src lab/src-packed/
	for p in $(pads); do mkdir -p lab/base/p$$p; cp lab/packed/p$$p/pad.o lab/base/p$$p/; done
	(cd lab && sha256sum --quiet -c "$(here)build/pads.sha256" && bash "$(old)/build/paired")
	(cd lab && sha256sum --quiet -c packed-objects.sha256 && sha256sum -c "$(here)build/paired.sha256")

originals:
	test -n "$(BUSTER)"
	mkdir refs
	(cd refs && bash "$(old)/build/controls" "$(BUSTER)" "$(old)/build/controls7195")
	(cd refs && sha256sum -c "$(here)build/control-binaries.sha256" && sha256sum -c "$(here)build/pads.sha256")

instruments:
	test -n "$(BUSTER)"
	bash "$(old)/tools/build-tools" "$(BUSTER)" "$(CURDIR)/stage"
	sed -i 's/^export EXCLUSIVE_OWNER=codex-7187-lexer$$/export EXCLUSIVE_OWNER=codex-7187-ready-6b37965b/' stage/tools/hold
	sed -i 's/codex-7187-lexer/codex-7187-ready-6b37965b/' stage/tools/prepare-sweep
	cp "$(old)/tools/places" stage/places-script
	cp "$(here)"/build/{packed,paired,control-binaries}.sha256 stage/
	cp stage/control-binaries.sha256 stage/controls.sha256
	printf 'int x;\n' > stage/int.c
	(cd stage && sha256sum --quiet -c tools.sha256 && sha256sum --quiet -c tiny-tools.sha256)

inputs:
	test -n "$(BUSTER)"
	mkdir source
	git -C "$(BUSTER)" archive f52284f6477a5f5e152c898d10e7bf29f80410f1 | tar -C source -xf -
	clang -O2 source/src/buster/tools/ci/fetch-pinned.c -o fetch-pinned
	./fetch-pinned wavefront "$(CURDIR)/wavefront-inputs"
	find -L wavefront-inputs -name .git -prune -o -type f -print0 | sort -z | xargs -0 sha256sum | sha256sum -c "$(here)checks/inputs.sha256"

# Re-link only, at every position. Each layout selects a profile pair and a
# read-only grouping, never a list of symbols or offsets specific to a pad.
LAYOUTS ?= t1 g k
.PHONY: layouts
layouts:
	(cd lab && sha256sum --quiet -c packed-objects.sha256 && sha256sum --quiet -c paired-objects.sha256)
	(cd lab && sha256sum --quiet -c "$(here)build/pads.sha256")
	@rec="$(here)build"; cd lab; \
	read -ra flags < <(sed -n 's/^buster-cc link //p' src/buster/app/drivers.flags); \
	for v in $(LAYOUTS); do \
	    profiles=$$rec/trial2; script=$$rec/alternatives/$$v.ld; checks=$$rec/alternatives; \
	    case $$v in t1) profiles=$$rec/trial1; script=$$profiles/isolated.ld; checks=$$rec;; esac; \
	    for side in s p; do \
	        src=packed; ord=cand; cores=1; \
	        if test $$side = p; then src=paired; ord=pair; cores=2; fi; \
	        arm=$$v$$side; \
	        case $$v in \
	            [t-z]) profiles=$$rec/early; script=$$rec/alternatives/$$arm.ld;; \
	            stable) profiles=$$rec/release; script=$$profiles/w$$side.ld; checks=$$rec; \
	                if test $$side = s; then arm=single; else arm=double; fi;; \
	        esac; \
	        mkdir "$$arm"; \
	        link=("$${flags[@]/src\/buster\/app\/cc.order/$$profiles/$$ord.order}"); \
	        for pad in $(pads); do \
	            path=$$arm/p$$pad; mkdir "$$path"; \
	            clang "base/p$$pad/pad.o" "packed/p$$pad/cc.o" "$$src/p$$pad/optimizer.o" \
	                -o "$$path/buster-cc" "$${link[@]}" -Wl,-T,"$$script"; \
	            test "$$(nm -S "$$path/buster-cc" | grep -Ec ' [tT] (wf_lex_tile_core$$|_ZL16wf_lex_tile_coreP)')" = $$cores; \
	        done; \
	        sha256sum -c "$$checks/$$arm.sha256"; \
	    done; \
	done

# Rebuild both former order files, then change only final link inputs.
.PHONY: from-packed
from-packed:
	cmp "$(old)/build/lexer.patch" "$(here)build/lexer.patch"
	(cd "$(here)build"; sha256sum --quiet -c release.sha256 -c lean-profiles.sha256 -c paired-profile.sha256)
	mkdir private release
	cp "$(here)build/lean-profiles/cc.order" "$(here)build/paired-profile/opt.order" private/
	bash "$(old)/build/pack-order" "$(here)build/lean-profiles" >release/cand.order
	bash "$(old)/build/pack-order" private >release/pair.order
	for side in cand pair; do cp "$(old)/build/isolated.ld" "release/$$side.ld"; done
	sha256sum --quiet -c "$(here)build/from-packed.sha256"
	patch --fuzz=0 -p1 <"$(here)build/layout.patch"
	for f in release/{cand,pair}.{ld,order}; do cmp "$(here)build/$$f" "$$f"; done
