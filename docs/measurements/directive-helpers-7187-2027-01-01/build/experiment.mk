# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Run from a clean directory. The pinned recipe checks both Trial 4 images
# before the directive patch is applied to a third, independent source tree.
here := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
t4 := $(abspath $(here)../../shared-lexer-readiness-7187-2027-01-01)
.DEFAULT_GOAL := experiment
include $(t4)/build/release.mk

# Only the static C archive changed since Trial 4. Don't replace host files.
ifneq ($(strip $(LIBDIR)),)
# release.mk extracts link flags from the archive produced by 'prepared'.
# Keep that extraction lazy even when the archive does not yet exist.
$(eval override link = -L$(abspath $(LIBDIR)) $(value link))
endif

.PHONY: experiment verify-inputs verify-images
verify-inputs:
	(cd "$(here).." && sha256sum --quiet -c pins.sha256)
	echo 'ba925a46def8f4c50eb962f76b773d53ac000eb2c056fdc13c941645bb9f4fd8  $(or $(LIBDIR),/usr/lib)/libc.a' | sha256sum -c -
	echo 'c336d48383874cffaab0dc4c5c359456d871f21380b746520dde5c7f4c125a67  '"$$(command -v clang)" | sha256sum -c -
	echo '0f8d53acaf6ff4990506a26739c12fb90315fdcc0430ec4c305ca75115774d4b  '"$$(command -v ld.lld)" | sha256sum -c -

prepared: | verify-inputs

trial.prepared: $(here)helpers.patch | all
	mkdir trial
	cp -a src trial/
	cd trial && patch -sp1 --fuzz=0 < "$(here)helpers.patch"
	cmp $(app)/cc.ld trial/$(app)/cc.ld
	cmp $(app)/cc.order trial/$(app)/cc.order
	cmp $(app)/cc.layout trial/$(app)/cc.layout
	cmp $(app)/opt.layout trial/$(app)/opt.layout
	for p in $(pads); do mkdir -p t5s/p$$p t5p/p$$p; done
	touch $@

t5s/p%/cc.o: trial.prepared
	cd trial && clang $(host) $(direct) -DBUSTER_WF_LEX_OWNER=1 $(common) $(app)/cc.c -o ../$@

t5s/p%/optimizer.o: trial.prepared
	cd trial && clang $(optflags) $(common) $(app)/opt.c -o ../$@

# Use the same phase reuse as release.mk. The pad object is always the
# one from the exact position. No new profiles, symbol lists or alignments.
define reuse_phase
t5s/p$(1)/cc.o: t5s/p$(2)/cc.o
	cp $$< $$@
t5s/p$(1)/optimizer.o: t5s/p$(2)/optimizer.o
	cp $$< $$@
endef
$(eval $(call reuse_phase,2112,0))
$(eval $(call reuse_phase,2640,528))
$(eval $(call reuse_phase,3168,1056))
$(eval $(call reuse_phase,3696,1584))

t5p/p%/buster-cc: t4s/p%/pad.o t5s/p%/cc.o t4p/p%/optimizer.o
	cd private && clang $(addprefix ../,$^) -o ../$@ $(link) -Wl,-T,"$(rec)release/pair.ld"

t5s/p%/buster-cc: t4s/p%/pad.o t5s/p%/cc.o t5s/p%/optimizer.o
	cd trial && clang $(addprefix ../,$^) -o ../$@ $(link) -Wl,-T,"$(rec)release/cand.ld"

experiment: $(foreach p,$(pads),t5s/p$(p)/buster-cc t5p/p$(p)/buster-cc)
	sha256sum t5{p,s}/p*/buster-cc > trial.sha256
	sha256sum t4s/p*/{pad,cc,optimizer}.o t4p/p*/optimizer.o t5s/p*/{cc,optimizer}.o > unstripped.sha256
	sha256sum --quiet -c "$(here)frozen.sha256"
	cat trial.sha256

verify-images: experiment
	cmp trial.sha256 "$(here)trial.sha256"
