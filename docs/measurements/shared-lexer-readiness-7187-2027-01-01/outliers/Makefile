# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use a fresh release.mk build and the same linker, from that build directory.
SHELL := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
here := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
pads := 0 528 1056 1584 2112 2640 3168 3696
release ?= $(here)../build
orders ?= $(here)orders
variants ?= d1 d2 d5

.PHONY: relink
relink:
	sha256sum --quiet -c "$(release)/t4s.sha256" -c "$(release)/t4p.sha256"
	@read -ra link < <(sed -n 's/^buster-cc link //p' src/buster/app/drivers.flags); \
	for v in $(variants); do \
	   path=$(orders)/$$v; \
	   cmp <(sed '/^wf_opt_driver_main$$/,$$d' "$$path/cand.order") <(sed '/^wf_opt_driver_main$$/,$$d' "$$path/pair.order"); \
	   for side in s p; do \
	       role=cand; cores=1; if test "$$side" = p; then role=pair; cores=2; fi; \
	       flags=("$${link[@]/src\/buster\/app\/cc.order/$$path/$$role.order}"); \
	       for p in $(pads); do \
	          out=$$v$$side/p$$p; mkdir -p "$$out"; test ! -e "$$out/buster-cc"; \
	          clang "t4s/p$$p/pad.o" "t4s/p$$p/cc.o" "t4$$side/p$$p/optimizer.o" \
	            -o "$$out/buster-cc" "$${flags[@]}" -Wl,-T,"$(release)/release/$$role.ld"; \
	          test "$$(nm -S "$$out/buster-cc" | grep -Ec ' [tT] (wf_lex_tile_core$$|_ZL16wf_lex_tile_coreP)')" = $$cores; \
	       done; \
	       sha256sum -c "$$path/$$v$$side.sha256"; \
	   done; \
	done
