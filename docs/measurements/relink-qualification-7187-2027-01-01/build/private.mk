# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Relink only, in the build directory produced by the previous replay.
private_dir := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
source_dir := $(abspath $(private_dir)../../startup-00129-7187-2027-01-01)
include $(source_dir)/build/layout.mk
private_flag := -Wl,--symbol-ordering-file=../t6p/tuned
private_images_new := $(foreach p,$(pads),t6p/p$(p)/buster-cc)
manifests := $(addprefix -c ,$(addprefix $(private_dir),frozen.sha256 trial.sha256 layout.sha256))
.NOTPARALLEL:
.PHONY: private-link verify-private
private-link:
	@sha256sum --quiet $(manifests) -c unstripped.sha256
	@$(MAKE) --no-print-directory -sf "$(private_dir)private.mk" SYSROOT="$(sys)" verify-inputs
	cmp "$(rec)release/pair.order" private/$(app)/cc.order
	cmp "$(app)/cc.ld" private/$(app)/cc.ld
	cmp "$(app)/drivers.flags" private/$(app)/drivers.flags
	test "$(words $(filter $(old_flag),$(link)))" = 1
	mkdir t6p
	@$(MAKE) --no-print-directory -sC t6p -f "$(private_dir)order.mk" orders
	cmp t6p/cand t6s/order
	@$(MAKE) --no-print-directory -sf "$(private_dir)private.mk" SYSROOT="$(sys)" $(private_images_new)
	sha256sum --quiet $(manifests) -c unstripped.sha256
	sha256sum t6p/p*/buster-cc | tee t6p/private.sha256

# Same three files and same flags as the t5p rule in experiment.mk.
# Keep the private optimizer's profile and linker script.
t6p/p%/buster-cc:
	mkdir -p $(@D)
	cd private && clang ../t4s/p$*/pad.o ../t5s/p$*/cc.o ../t4p/p$*/optimizer.o -o ../$@ \
	    $(subst $(old_flag),$(private_flag),$(link)) -Wl,-T,"$(rec)release/pair.ld"

verify-private:
	cmp t6p/private.sha256 "$(private_dir)private.sha256"
	cmp t6p/pair.patch "$(private_dir)pair.patch"
	sha256sum --quiet $(manifests) -c "$(private_dir)private.sha256" -c unstripped.sha256
