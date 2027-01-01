# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Fresh disposable builds of both matched programs from the Buster tree.
# Invocation is from an empty directory, make -j2 -f .../build/release.mk
# BUSTER=/absolute/path/to/buster all. The public linker inputs are frozen.
SHELL := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
pin := f52284f6477a5f5e152c898d10e7bf29f80410f1
tree := ee0e46f44f4734fb1315e51768bea11fe3b11a1f
rec := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
app := src/buster/app
pads := 0 528 1056 1584 2112 2640 3168 3696
prefix := $(app)/drivers.flags
host = $(shell cat "$(rec)host")
direct = $(shell sed -n 's/^buster-cc compile //p' $(prefix))
opt = $(shell sed -n 's/^buster-opt compile //p' $(prefix))
order = $(shell sed -n 's/^buster-cc compile .* -gline-tables-only /-gline-tables-only /p' $(prefix) | sed 's@/cc.layout@/opt.layout@')
entry := -Wl,-e,wf_cc_start
link = $(shell sed -n 's/^buster-cc link //p' $(prefix))
optflags = $(host) $(opt) -funique-internal-linkage-names -DBUSTER_WF_EMBED_OPT $(order)
common = -DBUSTER_WF_HOT_PAD_BYTES=$* -Isrc -c
shared_images := $(foreach p,$(pads),t4s/p$(p)/buster-cc)
private_images := $(foreach p,$(pads),t4p/p$(p)/buster-cc)
.PHONY: all
.SECONDARY:
all: $(shared_images) $(private_images) t4s/p0/ordinary
	sha256sum -c "$(rec)t4s.sha256" -c "$(rec)t4p.sha256"
	sha256sum -c "$(rec)ordinary.sha256"
	for p in $(pads); do \
	   test "$$(nm -S t4s/p$$p/buster-cc | grep -Ec ' [tT] (wf_lex_tile_core$$|_ZL16wf_lex_tile_coreP)')" = 1; \
	   test "$$(nm -S t4p/p$$p/buster-cc | grep -Ec ' [tT] (wf_lex_tile_core$$|_ZL16wf_lex_tile_coreP)')" = 2; \
	done

prepared:
	test -n "$(BUSTER)" && test "$$(git -C "$(BUSTER)" rev-parse '$(pin)^{tree}')" = "$(tree)"
	(cd "$(rec)" && sha256sum --quiet -c release.sha256 -c lean-profiles.sha256 -c paired-profile.sha256)
	cmp <(sed '/^wf_opt_driver_main$$/,$$d' "$(rec)release/cand.order") <(sed '/^wf_opt_driver_main$$/,$$d' "$(rec)release/pair.order")
	mkdir private
	git -C "$(BUSTER)" archive $(pin) src | tar -xf -
	patch -p1 --fuzz=0 < "$(rec)lexer.patch"
	cp "$(rec)lean-profiles/cc.layout" $(app)/cc.layout
	cat "$(rec)"lean-profiles/opt.layout.* > $(app)/opt.layout
	cp "$(rec)release/cand.order" $(app)/cc.order
	cp -a src private/
	test "$$(grep -c '^#ifdef BUSTER_WF_LEX_USER$$' private/src/buster/compiler/unit.c)" = 1
	test "$$(grep -c '^#if BUSTER_WF_SHARED_LEX$$' private/src/buster/compiler/lex_api.h)" = 1
	sed -i 's/^#ifdef BUSTER_WF_LEX_USER$$/#if 0 \/\/ Restore private scanner only in this control./' private/src/buster/compiler/unit.c
	sed -i 's/^#if BUSTER_WF_SHARED_LEX$$/#if 0 \/\/ Private scanner uses internal linkage./' private/src/buster/compiler/lex_api.h
	cat "$(rec)"paired-profile/opt.layout.* > private/$(app)/opt.layout
	cp "$(rec)release/pair.order" private/$(app)/cc.order
	for p in $(pads); do mkdir -p t4s/p$$p t4p/p$$p; done
	clang --version
	ld.lld --version
	getconf GNU_LIBC_VERSION
	touch $@

t4s/p%/pad.o: prepared
	clang -DWF_PAD_BYTES=$* -c src/buster/tools/dev/pad.c -o $@

t4s/p%/cc.o: prepared
	clang $(host) $(direct) -DBUSTER_WF_LEX_OWNER=1 $(common) $(app)/cc.c -o $@

t4s/p%/optimizer.o: prepared
	clang $(optflags) $(common) $(app)/opt.c -o $@

t4p/p%/optimizer.o: prepared
	cd private && clang $(optflags) $(common) $(app)/opt.c -o ../$@

# Ordered objects depend only on phase modulo 64. Use separate pad.o files
# and verify every resulting image against its complete SHA-256 digest.
define copy_phase
t4s/p$(1)/cc.o: t4s/p$(2)/cc.o
	cp $$< $$@
t4s/p$(1)/optimizer.o: t4s/p$(2)/optimizer.o
	cp $$< $$@
t4p/p$(1)/optimizer.o: t4p/p$(2)/optimizer.o
	cp $$< $$@
endef
$(eval $(call copy_phase,2112,0))
$(eval $(call copy_phase,2640,528))
$(eval $(call copy_phase,3168,1056))
$(eval $(call copy_phase,3696,1584))

t4s/p%/buster-cc: t4s/p%/pad.o t4s/p%/cc.o t4s/p%/optimizer.o
	clang $^ -o $@ $(link) -Wl,-T,"$(rec)release/cand.ld"

t4p/p%/buster-cc: t4s/p%/pad.o t4s/p%/cc.o t4p/p%/optimizer.o
	cd private && clang $(addprefix ../,$^) -o ../$@ $(link) -Wl,-T,"$(rec)release/pair.ld"

t4s/p0/ordinary: t4s/p0/pad.o t4s/p0/cc.o t4s/p0/optimizer.o
	clang $^ -o $@ $(filter-out $(entry),$(link)) -Wl,-T,"$(rec)release/cand.ld"

# Independent reconstruction from the emitted ELF inputs. Run this in the
# same directory after 'all', with the complete results directory available.
.PHONY: check-layout
check-layout:
	sha256sum --quiet -c "$(rec)t4s.sha256" -c "$(rec)t4p.sha256"
	clang -std=c17 -O2 -Wall -Wextra -Werror "$(rec)../tools/layout.c" -o layout
	@fresh="$$(mktemp -d ./regenerated.XXXXXXXX)"; \
	for side in cand pair; do \
	    optimizer=t4s; profile=lean-profiles; \
	    if test $$side = pair; then optimizer=t4p; profile=paired-profile; fi; \
	    ./layout t4s/p0/cc.o "$$optimizer/p0/optimizer.o" \
	        "$(rec)lean-profiles/cc.order" "$(rec)$$profile/opt.order" \
	        src/buster/compiler/lex_api.h "$(rec)../checks/static/ir-owners.txt" \
	        "$(rec)template.ld" "$$fresh/$$side.order" "$$fresh/$$side.ld" src/buster/compiler/lex.c; \
	    for suffix in ld order; do \
	        cmp "$$fresh/$$side.$$suffix" "$(rec)release/$$side.$$suffix"; \
	        sha256sum "$(rec)release/$$side.$$suffix"; \
	    done; \
	done

# Optional sensitivity check. Keep the private lexer's constants in the
# optimizer region. The analogous shared re-link must equal t4s exactly.
.PHONY: isolated
isolated:
	sha256sum --quiet -c "$(rec)t4s.sha256" -c "$(rec)t4p.sha256"
	mkdir isolated
	@for p in $(pads); do \
	    mkdir "isolated/p$$p"; \
	    clang t4s/p$$p/{pad,cc,optimizer}.o -o isolated/p$$p/check $(link) -Wl,-T,"$(rec)alternatives/xs.ld"; \
	    cmp t4s/p$$p/buster-cc isolated/p$$p/check; \
	    (cd private; clang ../t4s/p$$p/{pad,cc}.o ../t4p/p$$p/optimizer.o \
	        -o ../isolated/p$$p/buster-cc $(link) -Wl,-T,"$(rec)alternatives/xp.ld"); \
	done
	sha256sum -c "$(rec)isolated.sha256"
