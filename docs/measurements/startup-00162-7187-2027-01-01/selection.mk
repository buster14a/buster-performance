# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Historical data selects inputs only. The counts come from the 220 pinned
# primary sources, before expansion, so includes do not affect selection.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
directory := wavefront-inputs/c-testsuite/tests/single-exec
prefix ?= $(CURDIR)
pads := 0 528 1056 1584 2112 2640 3168 3696
.PHONY: census focus-table lists
census:
	@sha256sum --quiet -c sources.sha256
	cd "$(directory)"
	awk '
	  /^[[:space:]]*#[[:space:]]*(if|ifdef|ifndef|elif)([^_[:alnum:]]|$$)/ {
	      op=$$0; sub(/^[[:space:]]*#[[:space:]]*/,"",op); sub(/[^_[:alnum:]].*$$/,"",op)
	      n[FILENAME,op]++; total[FILENAME]++
	  }
	  END {for(file in total)printf "%s\t%d\t%d\t%d\t%d\t%d\n",file,n[file,"if"],n[file,"ifdef"],n[file,"ifndef"],n[file,"elif"],total[file]}
	' *.c | sort | (printf 'input\tif\tifdef\tifndef\telif\ttotal\n'; cat)

focus-table:
	@awk -F '\t' '
	  FNR==1 {next}
	  FNR==NR {
	      if($$1!=0 || $$6<=0 || $$5-$$4!=$$6 || failed[$$2,$$3]++)exit 1
	      inputs[$$3]=1; before++; next
	  }
	  {if(!$$6 || $$6!=$$2+$$3+$$4+$$5 || cond[$$1])exit 1; cond[$$1]=$$6; lines+=$$6}
	  END {
	      if(before!=72 || length(inputs)!=60 || length(cond)!=18 || lines!=100)exit 1
	      print "level\tpad\tinput\tprior_direct\tconditionals"
	      for(level=0;level<=2;level+=2)for(pad=0;pad<=3696;pad+=528)for(i=1;i<=220;i++){
	          file=sprintf("%05d.c",i)
	          old=(level==0 && ((pad SUBSEP file) in failed))
	          count=(file in cond) ? cond[file] : 0; if(!old && !count)continue
	          printf "%d\t%d\t%s\t%d\t%d\n",level,pad,file,old,count
	          selected++; found+=old; both+=(old && count>0)
	      }
	      if(selected!=350 || found!=72 || both!=10)exit 1
	  }
	' direct.tsv conditional.tsv

lists:
	@test "$$(printf %s "$(prefix)" | wc -c)" = 53
	$(MAKE) --no-print-directory -sf selection.mk focus-table | cmp focus.tsv -
	mkdir lists
	for level in 0 2; do
	    for pad in $(pads); do
	        awk -v level="$$level" -v pad="$$pad" -v dir="$(prefix)/$(directory)/" \
	            'NR>1 && $$1==level && $$2==pad {print dir $$3}' focus.tsv > "lists/f$$level-$$pad"
	    done
	done
	while read -r level pad source; do
	    printf '%s/%s/%s\n' "$(prefix)" "$(directory)" "$$source" > "lists/s$$level-$$pad"
	done < <(tail -n +2 slice.tsv)
	test "$$(find lists -type f | wc -l)" = 21
	(cd lists && sha256sum f[02]-* s[02]-*) >lists.sha256
