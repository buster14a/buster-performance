# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Inspect exactly the files linked by experiment.mk, without running them.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
export SOURCE_DATE_EPOCH := 1700000000
where := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
t4 := $(abspath $(where)../../shared-lexer-readiness-7187-2027-01-01)
old := $(abspath $(where)../../shared-lexer-7187-2027-01-01)/tools
ref := $(t4)/checks/static/t4s
pads := 0 528 1056 1584 2112 2640 3168 3696

.PHONY: audit
audit:
	@sha256sum --quiet -c "$(where)frozen.sha256" -c "$(where)trial.sha256" -c unstripped.sha256
	(cd "$(where).." && sha256sum --quiet -c pins.sha256)
	mkdir audit
	mkdir audit/pristine
	git -C "$(BUSTER)" archive f52284f6477a5f5e152c898d10e7bf29f80410f1 src | tar -C audit/pristine -xf -
	bash "$(old)/abi" audit/pristine trial "$(t4)/build/host" audit/types >audit/abi.log
	cmp audit/abi.log "$(t4)/checks/static/abi-final.txt"
	bash "$(old)/symbols" "$$PWD" t4s "$$PWD" audit/ref >audit/reference.log
	cmp audit/reference.log "$(ref)/symbols.log"
	# Ask the original symbol probe to check the original lexer inventory.
	# New declarations in the candidate have a separate exact delta below.
	cmp src/buster/compiler/lex.c trial/src/buster/compiler/lex.c
	bash "$(old)/symbols" "$$PWD" t5s "$$PWD" audit/elf >audit/symbols.log
	cmp audit/elf/api "$(ref)/api"
	# Import differences must be exactly the reviewed names, at each phase.
	cat "$(ref)/api" "$(where)shared.txt" | sort -u >audit/api
	cut -f2 "$(ref)/refs.tsv" >audit/expected-refs
	printf 'pad\tarm\tname\taddress_hex\tsize_hex\tspelling\n' >audit/functions.tsv
	for pad in $(pads); do
	    f=audit/elf/names-$$pad
	    awk 'NR==FNR{need[$$1]=1;next} $$4 in need {print $$4}' "$(ref)/linked.expected" "$$f" | sort | cmp "$(ref)/linked.expected" -
	    for arm in t4s t5s; do
	        nm -u "$$arm/p$$pad/optimizer.o" | awk '$$NF~/^wf_/ {print $$NF}' | sort -u >"audit/$$arm.imports"
	    done
	    comm -13 audit/t4s.imports audit/t5s.imports | cmp "$(where)shared.txt" -
	    comm -23 audit/t4s.imports audit/t5s.imports | cmp "$(where)retired.txt" -
	    for arm in t4s t5s; do
	        nm -g --defined-only "$$arm/p$$pad/cc.o" | awk '$$NF~/^wf_/ {print $$NF}' | sort -u >"audit/$$arm.exports"
	    done
	    comm -13 audit/t4s.exports audit/t5s.exports | cmp "$(where)shared.txt" -
	    test -z "$$(comm -23 audit/t4s.exports audit/t5s.exports)"
	    readelf -Ws "t5s/p$$pad/cc.o" | awk '$$4=="FUNC" && $$5=="GLOBAL" && $$6=="HIDDEN" && $$7!="UND" {print $$8}' | sort -u >audit/hidden
	    test -z "$$(comm -23 "$(where)shared.txt" audit/hidden)"
	    echo "pad $$pad"
	    for arm in t4p t4s t5p t5s; do
	        exe=$$arm/p$$pad/buster-cc
	        count=$$(nm -S "$$exe" | grep -Ec ' [tT] (wf_lex_tile_core$$|_ZL16wf_lex_tile_coreP)')
	        case "$$arm" in t4p|t5p) test "$$count" = 2;; *) test "$$count" = 1;; esac
	        echo "$$arm $$count lexer cores $$(stat -c %s "$$exe") bytes"
	        nm -nS --defined-only "$$exe" | awk -v pad="$$pad" -v arm="$$arm" '
	            BEGIN { OFS="\t" }
	            NR==FNR && FNR==1 { for(i=2;i<=5;i++) if($$i==arm) col=i; next }
	            NR==FNR { want[$$1]=$$col; next }
	            $$3~/^[Tt]$$/ {
	                s=$$4
	                if (sub(/^_ZL/,"",s)) { len=s+0; sub(/^[0-9]+/,"",s); s=substr(s,1,len) }
	                if (s in want) { print pad,arm,s,$$1,$$2,$$4; got[s]++ }
	            }
	            END { for(s in want) if(got[s]!=want[s]) { print "wrong multiplicity",s,arm,pad >"/dev/stderr"; bad=1 }
	                  if(bad || !col)exit 1 }
	        ' "$(where)counts.tsv" - >>audit/functions.tsv
	    done
	    echo "132 lexer definitions, one each"
	    while read -r fn; do
	        test "$$(awk -v sym="$$fn" '$$4==sym && $$3~/^[Tt]$$/{n++}END{print n+0}' "$$f")" = 1
	        if grep -Eq " _ZL[0-9]+$$fn(P|m|j|v)" "$$f"; then echo "private clone $$fn"; exit 1; fi
	        awk -v sym="$$fn" '$$4==sym {print $$4,$$1,$$2}' "$$f"
	    done < "$(where)shared.txt"
	done >audit/ownership.log
	# Use the recorded direct-edge check with t4s as the comparator and
	# the extended API as roots. Check each distinct object phase and
	# verify the other four links use the same two object files.
	for p in 0 528 1056 1584; do
	    for obj in cc optimizer; do
	        cmp t5s/p$$p/$$obj.o t5s/p$$((p+2112))/$$obj.o
	    done
	    # Check all of the original exports, including callers that vanished
	    # from the optimized object when directive bodies left it.
	    sed -e 's/embed/t4s/g' -e "s|/p0/|/p$$p/|g" -e 's|^sed .* >api$$|cp ../api api|' \
	        -e 's|^cmp api roots$$|cp api roots|' "$(old)/specialization" >audit/specialization
	    bash audit/specialization "$$PWD" "audit/special-$$p" trial t5s >"audit/special-$$p.log"
	    d=audit/special-$$p
	    cmp "$$d/t4s.static" audit/expected-refs
	    cmp "$$d/t5s.static" audit/expected-refs
	    cmp "$$d/closure" "$(ref)/closure"
	    echo "phase $$p"
	    head -5 "audit/special-$$p.log"
	    awk '{n+=$$2} END{print n,"fixed storage relocations in t5s"}' "$$d/t5s.static"
	    sha256sum "$$d"/{t4s,t5s}.list "$$d"/closure
	done >audit/specialization.log
	# Validate the three extra aggregate types crossing the new interface.
	for side in owner user; do
	    awk '/^ *0 \| struct (WfMacro|WfHdrIncPoint|WfHdrOpened)$$/{on=1} on{print} on && /\[sizeof=/{on=0}' "audit/types/$$side.records" > "audit/$$side.added"
	    test "$$(grep -c '\[sizeof=' "audit/$$side.added")" = 3
	done
	cmp audit/owner.added audit/user.added
	test -z "$$(comm -23 "$(where)shared.txt" "$(ref)/closure")"
	sha256sum --quiet -c "$(where)frozen.sha256" -c "$(where)trial.sha256" -c unstripped.sha256
	echo 'Verified source ownership, field layouts, linked scanner, helper imports and direct specialization.'
