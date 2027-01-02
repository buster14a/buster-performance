# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Use a new scratch directory for every replay. Read only the pinned archive.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
.NOTPARALLEL:
export LC_ALL := C
.DEFAULT_GOAL := replay
here := $(CURDIR)
prior := $(abspath ../startup-00162-7187-2027-01-01)
aa := $(abspath ../startup-aa-7187-2027-01-01)
pin := $(abspath ../startup-position-7187-2027-01-01)
flags := -std=c17 -O2 -Wall -Wextra -Werror $(CFLAGS)
.PHONY: inputs generate inventory replay

inputs:
	@cd ..
	sha256sum --quiet -c "$(here)/inputs.sha256"
	cd "$(pin)"
	sha256sum --quiet -c SHA256SUMS
	test "$$(find records/A* -type f | wc -l)" = 1000

generate: inputs
	@test -n "$(out)" && mkdir "$(out)"
	cd "$(out)"
	mkdir tables build records
	cp "$(pin)/freeze/lists.sha256" .
	for file in frozen trial private candidate layout; do
	    cp "$(pin)/freeze/images.sha256" "build/$$file.sha256"
	done
	cp -R "$(pin)"/records/A* records/
	find records -name '*.xz' -exec xz -T1 -d {} +
	test "$$(find records -name '*.log' | wc -l)" = 1000
	patch -s --fuzz=0 -o read.base "$(prior)/decide.c" <"$(aa)/reader.patch"
	sed 's/100 \* 140 + 30/200 * 140 + 30/' read.base >read.original
	patch -s --fuzz=0 -o read.inc read.original <"$(pin)/exceptions.patch"
	$(CC) $(flags) -I. -I"$(prior)" "$(here)/study.c" -lm -o study
	./study
	for t in blocks contrasts exceptions; do cmp "$$t.tsv" "$(pin)/tables/$$t.tsv"; done
	grep -E '^(block|A)' "$(pin)/tables/ranks.tsv" | cmp - ranks.tsv
	for s in valid all; do
	    file=case-risk.tsv
	    if [[ $$s == valid ]]; then file=clean-case-risk.tsv; fi
	    awk -v s="$$s" '$$1==s && $$5=="case" && ($$4=="median" || $$4=="mean") {
	        print $$2,$$3,0,$$4,"false_veto",$$8,$$6
	    }' tables/false.tsv >old
	    awk -v s="$$s" '$$1==s && $$4==28 && $$5=="clustered" && ($$6=="median" || $$6=="mean") && ($$7=="case" || $$7=="any_pair") {
	        print $$2,$$3,1,$$6,$$7 "_miss",$$10,$$8
	    }' tables/miss.tsv >>old
	    awk 'NR>1 && $$3<=1 {print $$1,$$2,$$3,$$4,$$5,$$6,$$7}' "$(pin)/tables/$$file" | sort | cmp - <(sort old)
	done
	echo "Matched baseline, exceptions, ranks and full shifts at 17d835408a."
	awk -f "$(here)/tables.awk" tables/{false,miss}.tsv >tables/controls.md
	awk -f "$(here)/audit.awk" tables/{null,k*,false,guard,miss,given-pass}.tsv
	awk 'BEGIN {OFS="\t"; split("t4p t4s t5p t5s t6p t7s t6s",names)}
	     /^# block/ {split(FILENAME,parts,"/"); id=parts[2]; level=substr($$4,2); pad=$$6}
	     /^# slot/ {a=$$6; r=4*$$3+$$4; if(getline!=1 || $$1!=1 || $$3!=0 || n[a]++!=r) exit 2
	         v[a]=v[a] OFS $$2}
	     /^# end/ {for(i=1;i<=7;i++){a=names[i]; if(n[a]!=28) exit 2
	         print id,level,pad,a v[a]; delete v[a]; delete n[a]}}' records/A*/*.log >raw.tsv
	cmp raw.tsv samples.tsv
	echo "Confirmed raw order and counts for all seven slots."

.PHONY: enumerate damage
enumerate:
	@cd "$(out)"
	$(CC) -std=c17 -O3 -Wall -Wextra -Werror "$(here)/enumerate.c" -o enumerate
	for pair in "A002 0 0" "A000 2 1584"; do
	    awk -v p="$$pair" '$$1" "$$2" "$$3==p && $$4!="t6s"' raw.tsv | cut -f5- | ./enumerate >enumerated
	    awk -v p="$$pair" '$$1" "$$3" "$$4==p && $$5!="even" && !(FILENAME~/k28/ && $$5=="scattered")' \
	        tables/k*.tsv | cut -f7- | cmp - enumerated
	    echo "$$pair matched direct enumeration of 42,484,681 masks."
	done

# Test the reader behind the hash check, in disposable copies only.
damage:
	@cd "$(out)"
	for test in child order copy launcher missing tail; do
	    mkdir "bad-$$test"
	    (
	        cd "bad-$$test"
	        ln -s ../{lists.sha256,build} .
	        mkdir -p records/A000
	        f=records/A000/00-s0-0.log
	        case $$test in
	            child) sed '31s/\t0\t/\t1\t/' "../$$f" >"$$f"; reason='child result' ;;
	            order) sed '30s/t4p/t4s/' "../$$f" >"$$f"; reason='slot' ;;
	            copy) sed '3s/151231610/151231609/' "../$$f" >"$$f"; reason='reused inode' ;;
	            launcher) sed '34s/majflt=0/majflt=1/g;34s/child_majflt=1/child_majflt=0/' "../$$f" >"$$f"; reason='launcher exception' ;;
	            missing) head -n -1 "../$$f" >"$$f"; reason='missing or truncated' ;;
	            tail) cat "../$$f" >"$$f"; echo bad >>"$$f"; reason='end of stream' ;;
	        esac
	        if ../study >log 2>&1; then exit 1; else test $$? = 2; fi
	        grep -q "$$reason" log
	    )
	done
	echo "Rejected six damaged raw inputs."

inventory:
	@find . -type f ! -path ./SHA256SUMS -printf '%P\n' | sort | cmp - <(cut -c67- SHA256SUMS)
	sha256sum --quiet -c SHA256SUMS

replay: inventory
	@temp=$$(mktemp -d)
	trap 'rm -rf -- "$$temp"' EXIT
	$(MAKE) --no-print-directory -s generate out="$$temp/result"
	diff -r tables "$$temp/result/tables"
	$(MAKE) --no-print-directory -s damage enumerate out="$$temp/result"
	echo "All tables reproduced byte for byte."
