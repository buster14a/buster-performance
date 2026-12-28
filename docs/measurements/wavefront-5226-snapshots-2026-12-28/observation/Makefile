# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Fresh-process object checks only. The observer is intentionally expensive.
SHELL = /bin/bash
.SHELLFLAGS := -eu -o pipefail -c
STUDY ?= $(CURDIR)/study
# Check generated results without shipping execution logs or raw captures.
match = test "$$(sha256sum < "$(2)" | cut -d' ' -f1)" = "$$(awk -v name="$(1)" '$$2 == name {print $$1}' "$(CURDIR)/expected.sha256")"
SRC := $(abspath $(STUDY)/compiler)
REV ?= e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f
R := $(abspath $(STUDY)/refs)
OUT ?= $(R)/proof
O := $(abspath $(OUT))
RAD := $(R)/raddebugger
GUI := $(R)/headers/usr/include
CACHE := $(R)/cache
CLANG ?= $(firstword $(wildcard $(CACHE)/buster/toolchain/*/llvm-*/bin/clang))
INCLUDE = $(shell "$(CLANG)" -print-resource-dir)/include
FLAGS = $(SRC)/src/buster/app/drivers.flags
HOST = $(shell tr '\000' ' ' < "$(R)/host-flags")
CFLAGS ?= -O0 -gline-tables-only
STRICT = -fno-strict-aliasing -fsigned-char -ffp-contract=off -Wall -Wextra -Werror -Wno-unused-function
driver = $(shell awk '$$1=="$(1)" && $$2=="$(2)" {$$1=$$2="";print}' "$(FLAGS)")
RADFLAGS = -c -w -O0 -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES \
 -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 '-DBUILD_GIT_HASH="5b0d5f6"' \
 -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local \
 -I"$(GUI)/freetype2" -I"$(GUI)/libpng16" -isystem "$(GUI)" -isystem "$(INCLUDE)" \
 -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include '-D__TIME__="12:34:56"' '-D__DATE__="Dec 24 2026"'

.PHONY: verify check pin drivers replay control inspect headers
verify: check
	cd "$(O)" && sha256sum -c "$(CURDIR)/objects.sha256"
	$(call match,dependencies.sha256,$(O)/dependencies.sha256)
	for n in raddbg radbin lnk; do \
	  for ext in obs jobs.tsv edges.tsv; do $(call match,$$n.$$ext,$(O)/$$n.$$ext); done; \
	done

check: inspect control fixture

pin:
	test "$$(git -C "$(SRC)" rev-parse HEAD)" = "$(REV)"
	test "$$(git -C "$(RAD)" rev-parse HEAD)" = 5b0d5f67a46af5fffa52322e95a116dabf393103
	test -x "$(CLANG)" && test -s "$(R)/host-flags"
	mkdir -p "$(O)" "$(RAD)/build"

drivers: pin
	cd "$(SRC)" && "$(CLANG)" $(HOST) $(call driver,buster-cc,compile) -Isrc src/buster/app/cc.c -o "$(O)/buster-cc" $(call driver,buster-cc,link)
	cd "$(SRC)" && "$(CLANG)" $(HOST) $(call driver,buster-wf,compile) -Isrc src/tests/compiler/driver.c -o "$(O)/buster-wf" $(call driver,buster-wf,link)
	cd "$(SRC)" && "$(CLANG)" -std=c17 -O2 -march=x86-64-v3 -maes -Isrc $(STRICT) src/tests/compiler/objcheck.c -o "$(O)/wf_objcheck"
	"$(CLANG)" $(HOST) $(CFLAGS) $(STRICT) -finstrument-functions -I"$(SRC)/src" observe.c -o "$(O)/observe" -lm
	cd "$(O)" && sha256sum buster-cc buster-wf wf_objcheck observe > tools.sha256

# All three arms get the same working directory, inputs, and date macros.
replay: drivers
	cd "$(RAD)/build" && for n in raddbg radbin lnk; do \
	  src=../src/$$n/"$$n"_main.c; if [[ $$n == lnk ]]; then src=../src/linker/lnk.c; fi; \
	  dest="$(O)/$$n"; \
	  "$(CLANG)" -M -MT input -MF "$$dest.deps" $(RADFLAGS) "$$src"; \
	  "$(O)/buster-cc" $(RADFLAGS) "$$src" -o "$$dest.o"; \
	  REPLAY_WALK="$$dest.walk" REPLAY_JOBS="$$dest.jobs.tsv" REPLAY_EDGES="$$dest.edges.tsv" REPLAY_OBJECT="$$dest.published.o" \
	    "$(O)/observe" $(RADFLAGS) "$$src" -o "$$dest.observed.o" > "$$dest.obs"; \
	  cmp "$$dest.o" "$$dest.observed.o"; cmp "$$dest.o" "$$dest.published.o"; \
	  test "$$(grep -c 'pre_elf_equal=1' "$$dest.obs")" = 6; \
	  sha256sum "$$dest.o" "$$dest.observed.o" "$$dest.published.o"; \
	done
	cd "$(RAD)/build" && awk '{for(i=1;i<=NF;i++) if($$i!="input:" && $$i!="\\") print $$i}' "$(O)"/{raddbg,radbin,lnk}.deps \
	  | LC_ALL=C sort -u | xargs -d '\n' sha256sum | sed -e 's|  $(GUI)/|  GUI/|' -e 's|  $(INCLUDE)/|  CLANG/|' \
	  | LC_ALL=C sort -k2 > "$(O)/dependencies.sha256"

control: replay
	cd "$(RAD)/build" && for n in raddbg radbin lnk; do \
	  src=../src/$$n/"$$n"_main.c; if [[ $$n == lnk ]]; then src=../src/linker/lnk.c; fi; \
	  dest="$(O)/$$n"; \
	  "$(O)/buster-wf" $(RADFLAGS) "$$src" -o "$$dest.test.o"; \
	  cmp "$$dest.o" "$$dest.test.o"; \
	  "$(O)/buster-wf" --census --census-json "$$dest.census.json" $(RADFLAGS) "$$src" -o "$$dest.censusonly.o" > "$$dest.census.log" 2>&1; \
	  if cmp -s "$$dest.test.o" "$$dest.censusonly.o"; then echo "unexpected census parity"; exit 1; fi; \
	  if "$(O)/buster-wf" --dump-mops "$$dest.tmp.wfo0" $(RADFLAGS) "$$src" -o "$$dest.dump.o" > "$$dest.dump.log" 2>&1; then exit 1; fi; \
	  grep -q 'over-aligned locals' "$$dest.dump.log"; \
	done

inspect: replay
	cd "$(O)" && PATH="$(dir $(CLANG)):$$PATH" ./wf_objcheck --jobs 3 --record object-check.jsonl raddbg.published.o radbin.published.o lnk.published.o

# Optional setup. Verify every archive before extracting any headers.
headers:
	mkdir -p "$(R)/headers"
	cd "$(R)/headers" && while read -r hash path; do \
	  if ! test -r "$$path"; then curl --fail --location --create-dirs --output "$$path" "https://deb.debian.org/debian/$$path"; fi; \
	done < "$(CURDIR)/debs.sha256" && sha256sum -c "$(CURDIR)/debs.sha256"
	cd "$(R)/headers" && while read -r hash path; do \
	  dpkg-deb --fsys-tarfile "$$path" | tar -xf - --no-same-owner --no-same-permissions './usr/include'; \
	done < "$(CURDIR)/debs.sha256"

.PHONY: fixture tiles
fixture: drivers
	cd fixture && for name in clock publication; do \
	  dest="$(O)/$$name"; \
	  "$(O)/buster-cc" -c -O0 "$$name.c" -o "$$dest.o"; \
	  REPLAY_WALK="$$dest.walk" REPLAY_OBJECT="$$dest.published.o" "$(O)/observe" -c -O0 "$$name.c" -o "$$dest.observed.o" > "$$dest.obs"; \
	  cmp "$$dest.o" "$$dest.observed.o"; cmp "$$dest.o" "$$dest.published.o"; \
	  test "$$(grep -c 'pre_elf_equal=1' "$$dest.obs")" = 6; \
	  $(CC) -no-pie "$$dest.published.o" -o "$$dest.exe"; "$$dest.exe"; \
	done
	grep -Fx 'completions=2 visibility_checked=6 different_from_file_end=3' "$(O)/clock.obs"
	grep -E '^start defs=9 .*keep=1 alias=1 ' "$(O)/publication.obs"
	grep -E '^retained=6 checks=0 ' "$(O)/publication.obs"
	readelf -Ws "$(O)/publication.published.o" | awk '$$8=="through_alias" && $$5=="WEAK" {alias=$$2} $$8=="hidden"{target=$$2} $$8=="kept"{keep=1} END{exit !(alias && alias==target && keep)}'

tiles: replay
	cd "$(RAD)/build" && for t in 4096 24576 49152; do for n in raddbg radbin lnk; do \
	  src=../src/$$n/"$$n"_main.c; if [[ $$n == lnk ]]; then src=../src/linker/lnk.c; fi; \
	  dest="$(O)/$$n.$$t"; \
	  "$(O)/buster-cc" --tile-target "$$t" $(RADFLAGS) "$$src" -o "$$dest.o"; \
	  cmp "$(O)/$$n.o" "$$dest.o"; \
	  REPLAY_JOBS="$$dest.jobs.tsv" REPLAY_EDGES="$$dest.edges.tsv" REPLAY_OBJECT="$$dest.published.o" \
	    "$(O)/observe" --tile-target "$$t" $(RADFLAGS) "$$src" -o "$$dest.observed.o" > "$$dest.obs"; \
	  cmp "$$dest.o" "$$dest.observed.o"; cmp "$$dest.o" "$$dest.published.o"; \
	  cmp "$(O)/$$n.edges.tsv" "$$dest.edges.tsv"; \
	  cmp <(cut -f1-24 "$(O)/$$n.jobs.tsv") <(cut -f1-24 "$$dest.jobs.tsv"); \
	  test "$$(grep -c 'pre_elf_equal=1' "$$dest.obs")" = 6; \
	  sha256sum "$$dest.published.o"; \
	done; done

# Only for the second revision with the standalone deferred-definition emitter.
.PHONY: asm reads watch
asm: drivers
	cd "$(SRC)/src/samples/compiler/values" && for dir in asc desc; do \
	  src="deferred_asm_$$dir"; \
	  "$(CLANG)" -std=gnu17 -Wno-deprecated-non-prototype -no-pie "$$src.c" "$${src}_main.c" -o "$(O)/$$src.ref"; \
	  "$(O)/$$src.ref" > "$(O)/$$src.expected"; \
	  for t in 4096 49152; do \
	    dest="$(O)/$$src.$$t"; \
	    flags=(-c --tile-target "$$t" -O0 -w -nostdinc -isystem "$(INCLUDE)" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include); \
	    "$(O)/buster-cc" "$${flags[@]}" "$$src.c" -o "$$dest.o"; \
	    REPLAY_WALK="$$dest.walk" REPLAY_OBJECT="$$dest.published.o" "$(O)/observe" "$${flags[@]}" "$$src.c" -o "$$dest.observed.o" > "$$dest.obs"; \
	    cmp "$$dest.o" "$$dest.observed.o"; cmp "$$dest.o" "$$dest.published.o"; \
	    test "$$(grep -c 'pre_elf_equal=1' "$$dest.obs")" = 6; \
	    $(CC) -no-pie "$${src}_main.c" "$$dest.published.o" -o "$$dest.exe"; \
	    "$$dest.exe" > "$$dest.actual"; cmp "$(O)/$$src.expected" "$$dest.actual"; \
	    cat "$$dest.walk" "$$dest.actual"; \
	  done; \
	done

watch: replay
	"$(CLANG)" $(HOST) -O1 -gline-tables-only -DWATCH_ACCESSES -fsanitize-coverage=func,trace-loads,trace-stores -fno-sanitize-link-runtime \
	  $(STRICT) -finstrument-functions -I"$(SRC)/src" observe.c -o "$(O)/observe-reads" -lm
	cd "$(RAD)/build" && for n in raddbg radbin lnk; do \
	  src=../src/$$n/"$$n"_main.c; if [[ $$n == lnk ]]; then src=../src/linker/lnk.c; fi; \
	  dest="$(O)/$$n.watch"; \
	  REPLAY_WALK="$$dest.walk" REPLAY_READS="$$dest.reads.tsv" REPLAY_JOBS="$$dest.jobs.tsv" REPLAY_EDGES="$$dest.edges.tsv" \
	    REPLAY_OBJECT="$$dest.published.o" "$(O)/observe-reads" $(RADFLAGS) "$$src" -o "$$dest.observed.o" > "$$dest.obs"; \
	  cmp "$(O)/$$n.o" "$$dest.observed.o"; cmp "$(O)/$$n.o" "$$dest.published.o"; \
	  for ext in jobs.tsv edges.tsv walk; do cmp "$(O)/$$n.$$ext" "$$dest.$$ext"; done; \
	  test "$$(grep -c 'pre_elf_equal=1' "$$dest.obs")" = 6; \
	  grep -E '^access=' "$$dest.obs" > "$$dest.access"; \
	  cat "$$dest.walk"; \
	done
	cd "$(O)" && sha256sum observe-reads >> tools.sha256

reads: watch
	for n in raddbg radbin lnk; do \
	  for ext in reads.tsv access walk; do $(call match,$$n.$$ext,$(O)/$$n.watch.$$ext); done; \
	  cp "$(O)/$$n.watch.reads.tsv" "$(O)/$$n.reads.tsv"; \
	done

# Linux, serial copy-on-write checkpoints. This does no timing.
ORDERS ?= cursor discovery reverse shuffle1 shuffle2 shuffle3 shuffle4
TILES ?= 4096 24576 49152
.PHONY: isolated iso-cc iso-fixture iso-matrix iso-control
isolated: verify tiles asm reads iso-fixture iso-matrix iso-control

iso-cc: pin
	"$(CLANG)" $(HOST) $(CFLAGS) $(STRICT) -DISOLATED_LOWERING -finstrument-functions -I"$(SRC)/src" observe.c -o "$(O)/isolate" -lm
	cd "$(O)" && sha256sum isolate > isolation.sha256

iso-fixture: iso-cc asm
	cd fixture && for name in clock publication discard tls; do \
	  dest="$(O)/$$name.isolated"; \
	  "$(O)/buster-cc" -c -O0 "$$name.c" -o "$$dest.reference.o"; \
	  ISOLATE_JOBS="$$dest.tsv" REPLAY_OBJECT="$$dest.published.o" "$(O)/isolate" -c -O0 "$$name.c" -o "$$dest.observed.o" > "$$dest.obs"; \
	  cmp "$$dest.reference.o" "$$dest.observed.o"; cmp "$$dest.reference.o" "$$dest.published.o"; \
	  grep -E '^(isolated|serial_elf_equal=1)' "$$dest.obs"; \
	  $(CC) -no-pie "$$dest.published.o" -o "$$dest.exe"; "$$dest.exe"; \
	done
	grep -E '^isolated raw .*incoming=508 entries=10 text_before=252 text_after=273$$' "$(O)/tls.isolated.obs"
	grep -E '^isolated retained=1 .*discarded=1 missed=0 failures=1 suppressed=1$$' "$(O)/discard.isolated.obs"
	cd fixture && status=0 && { ISOLATE_BARE=1 "$(O)/isolate" -c -O0 tls.c -o "$(O)/tls.invalid.o" > "$(O)/tls.negative" 2>&1 || status=$$?; } && \
	  test "$$status" = 3 && grep -F 'fn=tail serial=273 isolated=252' "$(O)/tls.negative" && grep -Fx 'independent text mismatches=1' "$(O)/tls.negative"
	cd "$(SRC)/src/samples/compiler/values" && for dir in asc desc; do \
	  src="deferred_asm_$$dir"; \
	  for t in 4096 49152; do \
	    ref="$(O)/$$src.$$t"; dest="$$ref.isolated"; \
	    REPLAY_OBJECT="$$dest.published.o" "$(O)/isolate" -c -w -O0 --tile-target "$$t" -nostdinc -isystem "$(INCLUDE)" \
	      -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include "$$src.c" -o "$$dest.observed.o" > "$$dest.obs"; \
	    cmp "$$ref.o" "$$dest.observed.o"; cmp "$$ref.o" "$$dest.published.o"; \
	    $(CC) -no-pie "$${src}_main.c" "$$dest.published.o" -o "$$dest.exe"; \
	    "$$dest.exe" > "$$dest.actual"; cmp "$(O)/$$src.expected" "$$dest.actual"; \
	  done; \
	done

iso-matrix: iso-cc tiles
	cd "$(RAD)/build" && for t in $(TILES); do for order in $(ORDERS); do for n in raddbg radbin lnk; do \
	  src=../src/$$n/"$$n"_main.c; if [[ $$n == lnk ]]; then src=../src/linker/lnk.c; fi; \
	  dest="$(O)/$$n.$$t.$$order"; \
	  ISOLATE_ORDER="$$order" ISOLATE_JOBS="$$dest.isolated.tsv" REPLAY_OBJECT="$$dest.rebuilt.o" "$(O)/isolate" --tile-target "$$t" $(RADFLAGS) \
	    "$$src" -o "$$dest.serial.o" > "$$dest.iso"; \
	  cmp "$(O)/$$n.o" "$$dest.serial.o"; cmp "$(O)/$$n.o" "$$dest.rebuilt.o"; \
	  grep -q '^isolated sealed_bytes=.* serial_jobs_so_far=0$$' "$$dest.iso"; \
	  grep -q '^isolated order_equal=1 ' "$$dest.iso"; grep -q '^replay order=isolated .*pre_elf_equal=1 ' "$$dest.iso"; \
	  if [[ $$order != cursor ]]; then $(call match,$$n.isolated.tsv,$$dest.isolated.tsv); fi; \
	  echo "PASS $$n $$t $$order $$(sha256sum < "$$dest.rebuilt.o" | cut -d' ' -f1)"; \
	done; done; done

iso-control: iso-cc replay
	cd "$(RAD)/build" && for n in raddbg radbin lnk; do \
	  src=../src/$$n/"$$n"_main.c; if [[ $$n == lnk ]]; then src=../src/linker/lnk.c; fi; \
	  dest="$(O)/$$n.conservative"; \
	  ISOLATE_CONSERVATIVE=1 ISOLATE_JOBS="$$dest.tsv" REPLAY_OBJECT="$$dest.rebuilt.o" "$(O)/isolate" $(RADFLAGS) "$$src" -o "$$dest.serial.o" > "$$dest.iso"; \
	  cmp "$(O)/$$n.o" "$$dest.serial.o"; cmp "$(O)/$$n.o" "$$dest.rebuilt.o"; \
	  grep -E '^isolated .*retries=' "$$dest.iso"; \
	done
	cd "$(RAD)/build" && status=0 && { ISOLATE_BARE=1 "$(O)/isolate" $(RADFLAGS) ../src/raddbg/raddbg_main.c -o "$(O)/raddbg.invalid.o" > "$(O)/raddbg.negative" 2>&1 || status=$$?; } && \
	  test "$$status" = 3 && grep -F 'fn=ui_push_squish serial=452 isolated=431' "$(O)/raddbg.negative" && grep -Fx 'independent text mismatches=1' "$(O)/raddbg.negative"

# Compare pre-materialization heuristics in a source-order-independent walk
# with periodic refresh at the serial cursor. Each case must reproduce ELF.
MENTIONS = 0 1 2 3 4 6 8 12 16 24 32 48 64
COMMITS = 0 1 8 16 32 64 128 256 512
.PHONY: preparation
preparation: iso-cc replay
	cd "$(RAD)/build" && for variant in $(addprefix m,$(MENTIONS)) $(addprefix w,$(COMMITS)); do \
	  mode=$${variant:0:1}; limit=$${variant:1}; \
	  if [[ $$mode == m ]]; then window=0; mentions=$$limit; order=shuffle1; else window=$$limit; mentions=0; order=cursor; fi; \
	  for n in raddbg radbin lnk; do \
	    src=../src/$$n/"$$n"_main.c; if [[ $$n == lnk ]]; then src=../src/linker/lnk.c; fi; \
	    dest="$(O)/$$n.$$variant"; \
	    ISOLATE_MIN="$$mentions" ISOLATE_WINDOW="$$window" ISOLATE_ORDER="$$order" ISOLATE_DEMANDS="$$dest.demands.tsv" \
	      ISOLATE_JOBS="$$dest.tsv" REPLAY_OBJECT="$$dest.rebuilt.o" "$(O)/isolate" $(RADFLAGS) \
	      "$$src" -o "$$dest.serial.o" > "$$dest.obs"; \
	    cmp "$(O)/$$n.o" "$$dest.serial.o"; cmp "$(O)/$$n.o" "$$dest.rebuilt.o"; \
	    if [[ $$variant == m0 ]]; then $(call match,$$n.demands.tsv,$$dest.demands.tsv); fi; \
	    echo "PASS $$n $$variant $$(sha256sum < "$$dest.rebuilt.o" | cut -d' ' -f1)"; \
	  done; \
	done
	$(CC) -std=c17 -O2 -Wall -Wextra -Werror prepare.c -o "$(O)/prepare"
	"$(O)/prepare" "$(O)" > "$(O)/preparation.tsv"
	$(call match,preparation.tsv,$(O)/preparation.tsv)

# #6564 follow-up. Prove execution of both arms of the incremental refresh.
PARENT := $(abspath $(STUDY)/compiler)
parent_flags = $(shell awk '$$1=="buster-cc" && $$2=="$(1)" {$$1=$$2="";print}' "$(PARENT)/src/buster/app/drivers.flags")
.PHONY: incremental
incremental: drivers iso-cc
	test "$(REV)" = 560d650c9f636f49f7e87ac10687f62c8c5779d1
	test "$$(git -C "$(PARENT)" rev-parse HEAD)" = e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f
	cd "$(PARENT)" && "$(CLANG)" $(HOST) $(call parent_flags,compile) -Isrc src/buster/app/cc.c -o "$(O)/parent-cc" $(call parent_flags,link)
	"$(CLANG)" -std=c17 -O2 -Wall -Wextra -Werror -fno-pie -c branch.c -o "$(O)/branch.o"
	"$(CLANG)" $(HOST) $(STRICT) -O0 -gline-tables-only -fno-pie -no-pie -finstrument-functions -fsanitize-coverage=trace-pc-guard,bb,no-prune \
	  -fno-sanitize-link-runtime -I"$(SRC)/src" observe.c "$(O)/branch.o" -lm -o "$(O)/branch"
	printf 'direction\tdefs\thidden\ttile\trefresh\tready\tnext\tsha256\n' > "$(O)/incremental.tsv"
	cd fixture && for dir in asc desc; do for more in 0 1 2; do for hidden in 0 1; do for t in 4096 49152; do \
	  src="refresh_$$dir.c"; dest="$(O)/refresh.$$dir.$$more.$$hidden.$$t"; \
	  opts=(-DMORE="$$more" -DHIDDEN="$$hidden" -O0); \
	  "$(CLANG)" -std=gnu17 -no-pie "$${opts[@]}" "$$src" refresh_main.c -o "$$dest.ref"; \
	  "$$dest.ref" > "$$dest.expected"; grep -qx '2 7 62' "$$dest.expected"; \
	  opts+=(-c --tile-target "$$t" "$$src"); \
	  "$(O)/parent-cc" "$${opts[@]}" -o "$$dest.parent.o"; \
	  "$(O)/buster-cc" "$${opts[@]}" -o "$$dest.stock.o"; \
	  BRANCH_TRACE="$$dest.trace" REPLAY_WALK="$$dest.walk" "$(O)/branch" "$${opts[@]}" -o "$$dest.covered.o" > "$$dest.log"; \
	  REPLAY_OBJECT="$$dest.rebuilt.o" "$(O)/isolate" "$${opts[@]}" -o "$$dest.serial.o" > "$$dest.obs"; \
	  for suffix in stock covered rebuilt serial; do cmp "$$dest.parent.o" "$$dest.$$suffix.o"; done; \
	  n=$$((63+more)); grep -q "^defs=$$n single_calls=4 " "$$dest.walk"; \
	  grep -q '^isolated sealed_bytes=.* serial_jobs_so_far=0$$' "$$dest.obs"; \
	  vis=DEFAULT; if ((hidden)); then vis=HIDDEN; fi; \
	  readelf -Ws "$$dest.rebuilt.o" | awk -v vis="$$vis" '$$8=="block_target" && $$6==vis && $$7=="UND"{n++} END{exit n!=1}'; \
	  actual=$$(nm -n "$$dest.rebuilt.o" | awk '$$2=="t" && $$3 ~ /^(last|emit|forward|bottom)$$/ {print $$3}' | paste -sd ' '); \
	  expect='emit forward last bottom'; if [[ $$dir == desc ]]; then expect='last emit bottom forward'; fi; test "$$expect" = "$$actual"; \
	  $(CC) -no-pie "$$dest.rebuilt.o" refresh_main.c -o "$$dest.exe"; "$$dest.exe" > "$$dest.actual"; cmp "$$dest.expected" "$$dest.actual"; \
	  cut -d' ' -f1 "$$dest.trace" | addr2line -e "$(O)/branch" > "$$dest.lines"; \
	  hits=$$(paste "$$dest.trace" "$$dest.lines" | awk -v n="$$n" -v dir="$$dir" \
	    '/\/lower.c:38157$$/{a+=$$2}/\/lower.c:38167$$/{b+=$$2}/\/lower.c:38171$$/{c+=$$2} END{h=n>=64; if(a+0!=h||b+0!=h*(1+(dir=="asc"))||c+0!=h)exit 1; printf "%u\t%u\t%u",a,b,c}'); \
	  printf '%s\t%u\t%u\t%u\t%s\t%s\n' "$$dir" "$$n" "$$hidden" "$$t" "$$hits" "$$(sha256sum < "$$dest.rebuilt.o" | cut -d' ' -f1)" >> "$(O)/incremental.tsv"; \
	done; done; done; done
	cat "$(O)/incremental.tsv"
	$(call match,incremental.tsv,$(O)/incremental.tsv)

.PHONY: pending-cc pending-run
pending-cc: pin
	"$(CLANG)" $(HOST) $(CFLAGS) $(STRICT) -DISOLATED_LOWERING -DBOUNDED_TRIAL -finstrument-functions -I"$(SRC)/src" observe.c -o "$(O)/pending" -lm
	cd "$(O)" && sha256sum pending > pending.sha256

# policy.slots.KiB.layout.preparation, one temporary execution path.
# best = best fit without compaction. slide = compact on fragmentation.
PENDING_PAIRS = 8.1024.slide.0 16.1024.slide.0 64.1024.slide.0 256.1024.slide.0 \
 64.64.slide.0 64.256.slide.0 64.256.best.0 64.256.64.0 64.256.256.0 \
 64.256.1024.0 64.256.4096.0 256.256.slide.0 256.4096.slide.0 256.1024.256.0
PENDING_CASES ?= ready.1.1.best.0 $(foreach p,ready hints names,$(addprefix $(p).,$(PENDING_PAIRS))) names.64.256.256.4 names.256.1024.256.4

pending-run: pending-cc replay
	printf 'input\trelease\tslots\tcapacity\tcompact\tpeak_held\tpeak_charged\tconfirmed\tforecast\thits\tcheck_hits\tdirect\tfull_head\tdrops\toversize\tfragmented\tpacks\tdiscarded\taccepted\tchecks\tretries\tretry_tokens\tmax_try\tmax_direct\thit_tokens\taccepted_tokens\tdrop_tokens\tunused_tokens\tstored\tunpacked\tmoved\tmin_mentions\traw_retries\tblock\tpeak_live\tpeak_padding\n' > "$(O)/pending.tsv"
	cd "$(RAD)/build" && for trial in $(PENDING_CASES); do \
	  IFS=. read -r mode slots kib layout mentions <<< "$$trial"; \
	  unset ISOLATE_COMPACT ISOLATE_BLOCK ISOLATE_ORDER; \
	  if [[ $$layout == slide ]]; then export ISOLATE_COMPACT=1; \
	  elif [[ $$layout != best ]]; then export ISOLATE_BLOCK=$$layout; fi; \
	  for n in raddbg radbin lnk; do \
	    src=../src/$$n/"$$n"_main.c; if [[ $$n == lnk ]]; then src=../src/linker/lnk.c; fi; \
	    dest="$(O)/$$n.$$trial"; \
	    ISOLATE_RELEASE="$$mode" ISOLATE_SLOTS="$$slots" ISOLATE_KIB="$$kib" ISOLATE_MIN="$$mentions" ISOLATE_JOBS="$$dest.tsv" \
	      REPLAY_OBJECT="$$dest.rebuilt.o" "$(O)/pending" $(RADFLAGS) "$$src" -o "$$dest.serial.o" > "$$dest.obs"; \
	    cmp "$(O)/$$n.o" "$$dest.serial.o"; cmp "$(O)/$$n.o" "$$dest.rebuilt.o"; \
	    grep -q '^isolated sealed_bytes=.* serial_jobs_so_far=0$$' "$$dest.obs"; \
	    grep -q '^isolated order_equal=1 ' "$$dest.obs"; grep -q '^replay order=isolated .*pre_elf_equal=1 ' "$$dest.obs"; \
	    cut -f1-4,6 "$$dest.tsv" > "$$dest.order"; $(call match,$$n.order,$$dest.order); \
	    awk -F '\t' -v n="$$n" 'BEGIN{OFS=FS} $$1=="pending"{if(NF!=36)exit 1; $$1=n; print; k++} END{if(k!=1)exit 1}' "$$dest.obs" >> "$(O)/pending.tsv"; \
	    echo "PASS $$n $$trial $$(sha256sum < "$$dest.rebuilt.o" | cut -d' ' -f1)"; \
	  done; \
	done

.PHONY: pending pending-fixtures
pending: pending-run pending-fixtures
	$(call match,pending.tsv,$(O)/pending.tsv)

pending-fixtures: pending-cc drivers
	cd fixture && for name in discard clock publication tls; do \
	  dest="$(O)/$$name.waiting"; \
	  "$(O)/buster-cc" -c -O0 "$$name.c" -o "$$dest.reference.o"; \
	  for block in 64 256 4096; do \
	    ISOLATE_RELEASE=names ISOLATE_SLOTS=4 ISOLATE_KIB=4 ISOLATE_BLOCK="$$block" REPLAY_OBJECT="$$dest.$$block.o" \
	      "$(O)/pending" -c -O0 "$$name.c" -o "$$dest.observed.o" > "$$dest.$$block.obs"; \
	    cmp "$$dest.reference.o" "$$dest.observed.o"; cmp "$$dest.reference.o" "$$dest.$$block.o"; \
	    $(CC) -no-pie "$$dest.$$block.o" -o "$$dest.exe"; "$$dest.exe"; \
	    if [[ $$name == discard ]]; then grep -q '^isolated retained=1 .*discarded=1 missed=0 failures=1 suppressed=1$$' "$$dest.$$block.obs"; fi; \
	    if [[ $$name == tls ]]; then grep -q '^isolated raw .*incoming=508 entries=10 text_before=252 text_after=273$$' "$$dest.$$block.obs"; fi; \
	    echo "PASS $$name block=$$block"; \
	  done; \
	done

.PHONY: scan-cc
scan-cc: pin
	"$(CLANG)" $(HOST) $(CFLAGS) $(STRICT) -DISOLATED_LOWERING -DDIRECT_NAMES -finstrument-functions -I"$(SRC)/src" observe.c -o "$(O)/scan" -lm
	cd "$(O)" && sha256sum scan > scan.sha256

.PHONY: scan-guards scan-run scan-proof
scan-guards: pin
	$(CC) -std=c17 -O3 -march=x86-64-v4 -Wall -Wextra -Werror scanner-test.c -o "$(O)/guard"
	"$(O)/guard" > "$(O)/guard.txt"
	$(CC) -std=c17 -march=x86-64-v4 -O1 -g -no-pie -Wall -Wextra -Werror -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all scanner-test.c -o "$(O)/guard-san"
	"$(O)/guard-san" > "$(O)/guard-san.txt"
	cmp "$(O)/guard.txt" "$(O)/guard-san.txt"
	cat "$(O)/guard.txt"

scan_row = awk -F '\t' -v n="$$n" -v t="$$t" 'BEGIN{OFS=FS} $$1=="stream"{if(NF!=19)exit 1; $$1=n FS t; print; k++} END{if(k!=1)exit 1}' "$$dest.obs" >> "$(O)/stream.tsv"
scan-run: scan-guards scan-cc replay asm
	printf 'input\ttile\troots\tguesses\tin_tile\tpacked\tparam_tokens\ttokens\tdwords\tslices\tblocks\tpacked_blocks\ttail_blocks\tempty_blocks\tgathers\tidentifiers\tmatched_lanes\tdistinct\tduplicates\tmap_bytes\n' > "$(O)/stream.tsv"
	cd "$(RAD)/build" && for t in $(TILES); do for n in raddbg radbin lnk; do \
	  src=../src/$$n/"$$n"_main.c; if [[ $$n == lnk ]]; then src=../src/linker/lnk.c; fi; \
	  dest="$(O)/$$n.$$t.stream"; \
	  ISOLATE_JOBS="$$dest.tsv" REPLAY_OBJECT="$$dest.rebuilt.o" "$(O)/scan" --tile-target "$$t" $(RADFLAGS) \
	    "$$src" -o "$$dest.serial.o" > "$$dest.obs"; \
	  cmp "$(O)/$$n.o" "$$dest.serial.o"; cmp "$(O)/$$n.o" "$$dest.rebuilt.o"; \
	  $(call match,$$n.isolated.tsv,$$dest.tsv); \
	  grep -q '^isolated sealed_bytes=.* serial_jobs_so_far=0$$' "$$dest.obs"; grep -q '^isolated order_equal=1 ' "$$dest.obs"; \
	  $(scan_row); echo "PASS $$n $$t $$(sha256sum < "$$dest.rebuilt.o" | cut -d' ' -f1)"; \
	done; done
	cd fixture && for n in discard clock publication tls; do \
	  dest="$(O)/$$n.stream"; t=default; \
	  "$(O)/buster-cc" -c -O0 "$$n.c" -o "$$dest.reference.o"; \
	  REPLAY_OBJECT="$$dest.o" "$(O)/scan" -c -O0 "$$n.c" -o "$$dest.observed.o" > "$$dest.obs"; \
	  cmp "$$dest.reference.o" "$$dest.observed.o"; cmp "$$dest.reference.o" "$$dest.o"; \
	  $(CC) -no-pie "$$dest.o" -o "$$dest.exe"; "$$dest.exe"; \
	  $(scan_row); echo "PASS $$n default"; \
	done
	cd "$(SRC)/src/samples/compiler/values" && for dir in asc desc; do \
	  n="deferred_asm_$$dir"; \
	  for t in 4096 49152; do \
	    ref="$(O)/$$n.$$t"; dest="$$ref.stream"; \
	    REPLAY_OBJECT="$$dest.o" "$(O)/scan" -c -w -O0 --tile-target "$$t" -nostdinc -isystem "$(INCLUDE)" \
	      -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include "$$n.c" -o "$$dest.observed.o" > "$$dest.obs"; \
	    cmp "$$ref.o" "$$dest.observed.o"; cmp "$$ref.o" "$$dest.o"; \
	    $(CC) -no-pie "$$n"_main.c "$$dest.o" -o "$$dest.exe"; "$$dest.exe" > "$$dest.actual"; cmp "$(O)/$$n.expected" "$$dest.actual"; \
	    $(scan_row); echo "PASS $$n $$t"; \
	  done; \
	done

scan-proof: scan-run
	$(call match,stream.tsv,$(O)/stream.tsv)
	$(call match,guard.txt,$(O)/guard.txt)

.PHONY: opt-route
opt-route: pin
	"$(CLANG)" $(HOST) $(CFLAGS) $(STRICT) -finstrument-functions -I"$(SRC)/src" opt-route.c -o "$(O)/route" -lm

parent_opt = $(shell awk '$$1=="buster-opt" && $$2=="$(1)" {$$1=$$2="";print}' "$(PARENT)/src/buster/app/drivers.flags")
.PHONY: opt-control opt-check
opt-control: opt-route
	test "$(REV)" = 560d650c9f636f49f7e87ac10687f62c8c5779d1
	test "$$(git -C "$(PARENT)" rev-parse HEAD)" = e03e5b4b8ae2d7c0ab72d426a5515a7af3f5996f
	cd "$(SRC)" && "$(CLANG)" $(HOST) $(call driver,buster-opt,compile) -Isrc src/buster/app/opt.c -o "$(O)/buster-opt" $(call driver,buster-opt,link)
	cd "$(PARENT)" && "$(CLANG)" $(HOST) $(call parent_opt,compile) -Isrc src/buster/app/opt.c -o "$(O)/parent-opt" $(call parent_opt,link)
	cd "$(SRC)" && "$(CLANG)" -std=c17 -O2 -march=x86-64-v3 -maes -Isrc $(STRICT) src/tests/compiler/objcheck.c -o "$(O)/wf_objcheck"
	cd "$(O)" && sha256sum buster-opt parent-opt wf_objcheck route > route.sha256
	printf 'input\ttile\tcaptured\tdeferred_total\teager\tdeferred_emitted\tcheck_calls\ttries\tappends\tfallbacks\tdeferred_tokens\tfallback_tokens\tname_calls\tname_records\tinl_defs\twalks\tone_def\ttext\tcapture_bytes\tsha256\n' > "$(O)/opt.tsv"
	cd "$(RAD)/build" && for t in default 4096 24576 49152; do for n in raddbg radbin lnk; do \
	  src=../src/$$n/"$$n"_main.c; if [[ $$n == lnk ]]; then src=../src/linker/lnk.c; fi; \
	  dest="$(O)/$$n.$$t"; opts=(); \
	  if [[ $$t != default ]]; then opts=(--tile-target "$$t"); fi; \
	  for driver in parent-opt buster-opt route; do \
	    "$(O)/$$driver" $(subst -O0,-O2,$(RADFLAGS)) "$${opts[@]}" "$$src" -o "$$dest.$$driver.o" > "$$dest.$$driver.log"; \
	  done; \
	  cmp "$$dest.buster-opt.o" "$$dest.parent-opt.o"; cmp "$$dest.buster-opt.o" "$$dest.route.o"; \
	  hash=$$(sha256sum < "$$dest.buster-opt.o" | cut -d' ' -f1); \
	  printf '%s\t%s\t%s\t%s\n' "$$n" "$$t" "$$(cat "$$dest.route.log")" "$$hash" >> "$(O)/opt.tsv"; \
	  if [[ $$t == default ]]; then \
	    "$(O)/buster-opt" $(subst -O0,-O2,$(RADFLAGS)) --opt-verify="$$dest.record" "$$src" -o "$$dest.verified.o"; \
	    cmp "$$dest.buster-opt.o" "$$dest.verified.o"; grep -q "$$hash" "$$dest.record"; \
	  fi; \
	  echo "PASS $$n $$t $$hash"; \
	done; done
	cd "$(O)" && cat raddbg.default.record radbin.default.record lnk.default.record > compiler-opt.jsonl
	cd "$(O)" && PATH="$(dir $(CLANG)):$$PATH" ./wf_objcheck --jobs 1 --producer ./buster-opt --mode O2 --record object-opt.jsonl raddbg.default.buster-opt.o radbin.default.buster-opt.o lnk.default.buster-opt.o

opt-check: opt-control
	$(call match,opt.tsv,$(O)/opt.tsv)

.PHONY: errors-cc
errors-cc: pin
	"$(CLANG)" $(HOST) $(CFLAGS) $(STRICT) -DISOLATED_LOWERING -DDIRECT_NAMES -DDIAGNOSTIC_TRIAL -finstrument-functions -I"$(SRC)/src" observe.c -o "$(O)/reject" -lm
	"$(CLANG)" $(HOST) $(CFLAGS) $(STRICT) -DISOLATED_LOWERING -DDIRECT_NAMES -DDIAGNOSTIC_TRIAL -DBOUNDED_TRIAL -finstrument-functions -I"$(SRC)/src" observe.c -o "$(O)/reject-pending" -lm

ERROR_ORDERS ?= cursor discovery reverse shuffle1 shuffle2 shuffle3 shuffle4 ready hints names
.PHONY: errors-run errors
errors-run: errors-cc drivers
	printf 'direction\tmode\ttile\torder\tid\tcheck\taccepted\tnamed\tfailure_attempts\tfirst_speculative_id\tspeculative_first_diff\tshadow_attempts\trequired_ids\tdiagnostic\n' > "$(O)/diagnostics.tsv"
	cd fixture && for dir in asc desc; do for m in 0 1 2 3 4 5; do for t in 4096 49152; do \
	  src="errors_$$dir.c"; dest="$(O)/$$dir.$$m.$$t"; opts=(-c -O0 -DMODE="$$m" --tile-target "$$t" "$$src"); \
	  for order in stock reference $(ERROR_ORDERS); do \
	    try="$$dest.$$order"; test ! -e "$$try.o"; \
	    unset ISOLATE_ORDER ISOLATE_RELEASE ERROR_REFERENCE; tool="$(O)/reject"; \
	    case $$order in \
	      stock) tool="$(O)/buster-cc";; \
	      reference) export ERROR_REFERENCE=1;; \
	      ready|hints|names) tool="$(O)/reject-pending"; export ISOLATE_RELEASE=$$order ISOLATE_SLOTS=4 ISOLATE_KIB=8 ISOLATE_BLOCK=256;; \
	      *) export ISOLATE_ORDER=$$order;; \
	    esac; \
	    code=0; "$$tool" "$${opts[@]}" -o "$$try.o" > "$$try.log" 2> "$$try.err" || code=$$?; \
	    test "$$code" = 1; test ! -e "$$try.o"; test -s "$$try.err"; \
	    if [[ $$order == stock ]]; then grep -q '^errors_.*: error: ' "$$try.err"; continue; fi; \
	    cmp "$$dest.stock.err" "$$try.err"; grep '^required' "$$try.log" > "$$try.ids"; \
	    if [[ $$order == reference ]]; then continue; fi; \
	    cmp "$$dest.reference.ids" "$$try.ids"; \
	    printf '%s\t%u\t%u\t%s\t' "$$dir" "$$m" "$$t" "$$order" >> "$(O)/diagnostics.tsv"; \
	    awk -F '\t' -v m="$$m" 'BEGIN{OFS=FS} $$1=="attempt"{if(!count)first=$$2; count++; shadow+=($$3~/private_unreachable/)} \
	      $$1=="required"{seq=seq (seq?",":"") $$2; id=$$2; check=$$3} \
	      $$1=="stop"{if(id!=$$2||check!=$$3||check!=(m==2)||count<2)exit 1; stops++; print id,check,$$4,$$5,count,first,first!=id,0+shadow,seq} \
	      END{if(stops!=1)exit 1}' "$$try.log" | tr '\n' '\t' >> "$(O)/diagnostics.tsv"; \
	    cat "$$try.err" >> "$(O)/diagnostics.tsv"; \
	  done; \
	  echo "PASS $$dir $$m $$t $$(cat "$$dest.stock.err")"; \
	done; done; done

errors: errors-run
	$(call match,diagnostics.tsv,$(O)/diagnostics.tsv)
