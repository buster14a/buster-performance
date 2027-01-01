# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use a clean release.mk build and the same linker, from that build directory.
SHELL := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
here := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))
pads := 0 528 1056 1584 2112 2640 3168 3696
release ?= $(here)../build
variants ?= s4 s5c s6a s6b s7a s7b s7c s7d s8a s8b

.PHONY: relink read
relink:
	sha256sum --quiet -c "$(release)/t4s.sha256" -c "$(release)/t4p.sha256"
	@read -ra link < <(sed -n 's/^buster-cc link //p' src/buster/app/drivers.flags); \
	for v in $(variants); do \
	   path=$(here)orders/$$v; \
	   cmp <(sed '/^wf_opt_driver_main$$/,$$d' "$$path/s.order") <(sed '/^wf_opt_driver_main$$/,$$d' "$$path/p.order"); \
	   flags=(); \
	   for arg in "$${link[@]}"; do \
	       case $$arg in -Wl,--symbol-ordering-file=*) continue;; esac; \
	       case $$v in s4|s5c|s6a|s6b) if test "$$arg" = "-Wl,-T,src/buster/app/cc.ld"; then continue; fi;; esac; \
	       flags+=("$$arg"); \
	   done; \
	   for side in s p; do \
	       cores=1; if test "$$side" = p; then cores=2; fi; \
	       for p in $(pads); do \
	          out=$$v$$side/p$$p; mkdir -p "$$out"; test ! -e "$$out/buster-cc"; \
	          clang "t4s/p$$p/pad.o" "t4s/p$$p/cc.o" "t4$$side/p$$p/optimizer.o" \
	            -o "$$out/buster-cc" "$${flags[@]}" -Wl,--symbol-ordering-file="$$path/$$side.order" -Wl,-T,"$$path/$$side.ld"; \
	          test "$$(nm -S "$$out/buster-cc" | grep -Ec ' [tT] (wf_lex_tile_core$$|_ZL16wf_lex_tile_coreP)')" = $$cores; \
	       done; \
	       cmp <(head -8 "$(here)places/$$v$$side-O0.places") <(head -8 "$(here)places/$$v$$side-O2.places"); \
	       head -8 "$(here)places/$$v$$side-O0.places" | sha256sum -c -; \
	   done; \
	done

read:
	test -n "$(OUT)"
	$(CC) -std=c17 -O2 -Wall -Wextra -Werror "$(here)groups.c" -o "$(OUT)/groups"
	@echo $$'screen\tlevel\tjob\tref\ttrial\tpad\tmean_ref_medians\tmean_trial_medians\tdelta_medians\tdelta_launch_mean\tpads_medians_up\tpositive_medians\tlargest_increase\tunits_up_5plus\tunits_up_all' >"$(OUT)/table.tsv"
	@for level in 0 2;do \
	    while read -r tag reps programs; do \
	       prefix="$(here)raw/$$tag-O$$level"; \
	       cat "$$prefix"-*.part | sha256sum --quiet -c "$$prefix.sha256"; \
	       cat "$$prefix"-*.part | "$(OUT)/groups" "$$tag" "$$level" "$$reps" $$programs >>"$(OUT)/table.tsv"; \
	    done <"$(here)plan"; \
	done
	cmp "$(OUT)/table.tsv" "$(here)table.tsv"
