# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# On rebuilt images only. Check both complete links and compare offsets of
# every direct text function, including functions outside the order file.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
.ONESHELL:
export LC_ALL := C
root := $(dir $(realpath $(lastword $(MAKEFILE_LIST))))
t5 := $(abspath $(root)../../directive-helpers-7187-2027-01-01)
t4 := $(abspath $(root)../../shared-lexer-readiness-7187-2027-01-01)
.PHONY: audit
audit:
	@sha256sum --quiet -c "$(root)frozen.sha256" -c "$(root)trial.sha256" -c "$(root)layout.sha256" -c "$(root)private.sha256" -c unstripped.sha256
	tmp=$$(mktemp -d)
	trap 'rm -rf -- "$$tmp"' EXIT
	mkdir -p match
	printf 'pad\tarm\ttext\tdriver\tdirect_functions\tmoved_direct\tselected\tlexer_cores\told_opt_size_hex\tnew_opt_size_hex\tmoved_opt\topt_start_window_changes\topt_end_window_changes\tdirect_offsets_sha256\n' > match/audit.tsv
	printf 'pad\tarm\tfunction\told_hex\tnew_hex\tsize_hex\n' > match/sites.tsv
	for pad in 0 528 1056 1584 2112 2640 3168 3696; do
	    for arm in t5s t6s t5p t6p; do
	        f=$$arm/p$$pad/buster-cc
	        readelf -Wl "$$f" >"$$tmp/$$arm.load"
	        readelf -WS "$$f" >"$$tmp/$$arm.sections"
	        text=$$(awk '$$2==".text"{print substr($$4,11)}' "$$tmp/$$arm.sections")
	        nm -S --defined-only "$$f" | awk 'NF==4 && $$3~/^[Tt]$$/{print $$4,substr($$1,11),substr($$2,9)}' | sort >"$$tmp/$$arm"
	        driver=$$(awk '$$1=="wf_opt_driver_main"{print $$2}' "$$tmp/$$arm")
	        test -n "$$text" && test -n "$$driver"
	        awk -v base="$$text" -v limit="$$driver" '
	          function hex(x, i,v) {for(i=1;i<=length(x);i++)v=v*16+index("0123456789abcdef",substr(x,i,1))-1;return v}
	          hex($$2)>=hex(base) && hex($$2)<hex(limit){print $$1,hex($$2)-hex(base),$$3}
	        ' "$$tmp/$$arm" > "$$tmp/$$arm.direct"
	        if [[ $$arm == t5* ]]; then continue; fi
	        old=t5$${arm:2}
	        cmp "$$tmp/$$old.load" "$$tmp/$$arm.load"
	        # Reordering the private optimizer changes alignment fill by up
	        # to one line. Neither the start nor another section may move.
	        for v in "$$old" "$$arm"; do
	            awk '$$2==".text_opt" {$$6="SIZE"} {print}' "$$tmp/$$v.sections" >"$$tmp/$$v.normal"
	        done
	        cmp "$$tmp/$$old.normal" "$$tmp/$$arm.normal"
	        old_size=$$(awk '$$2==".text_opt"{print $$6}' "$$tmp/$$old.sections")
	        new_size=$$(awk '$$2==".text_opt"{print $$6}' "$$tmp/$$arm.sections")
	        delta=$$((16#$$new_size - 16#$$old_size))
	        if [[ $$arm == t6s ]]; then test $$delta = 0; fi
	        [[ $$delta == 0 || $$delta == 64 || $$delta == -64 ]]
	        awk -v side="$$old" '
	            NR==FNR && FNR==1 {for(i=2;i<=5;i++)if($$i==side)col=i;next}
	            NR==FNR {want[$$1]=$$col;next}
	            {s=$$1; if(sub(/^_ZL/,"",s)){len=s+0; sub(/^[0-9]+/,"",s); s=substr(s,1,len)}
	             if(s in want)got[s]++}
	            END{if(!col)exit 1; for(s in want)if(want[s]!=got[s]){print "wrong definition count",s,side;exit 1}}
	        ' "$(t5)/build/counts.tsv" "$$tmp/$$arm"
	        awk 'NR==FNR{want[$$1]=1;next} $$1 in want{print $$1}' "$(t4)/checks/static/t4s/linked.expected" "$$tmp/$$arm" |
	            cmp "$(t4)/checks/static/t4s/linked.expected" -
	        cores=$$(grep -Ec '^(wf_lex_tile_core |_ZL16wf_lex_tile_coreP)' "$$tmp/$$arm")
	        offsets=$$(sha256sum "$$tmp/$$arm.direct" | cut -d' ' -f1)
	        n=$$(wc -l <"$$tmp/$$arm.direct")
	        paste "$$tmp/$$old" "$$tmp/$$arm" | awk -v p="$$pad" -v arm="$$arm" -v base="$$text" -v entry="$$driver" \
	            -v oldlen="$$old_size" -v newlen="$$new_size" -v count="$$n" -v cores="$$cores" -v digest="$$offsets" '
	            BEGIN {OFS="\t"; opt=0; crosses=0; spans=0}
	            function hex(x, i,v) {for(i=1;i<=length(x);i++)v=v*16+index("0123456789abcdef",substr(x,i,1))-1;return v}
	            NR==FNR {want[$$1]=1;next}
	            {
	                if(NF!=6 || $$1!=$$4 || $$3""!=$$6"")exit 1
	                if($$2""!=$$5""){
	                    if(hex($$2)>=hex(base) && hex($$2)<hex(entry) && hex($$5)>=hex(base) && hex($$5)<hex(entry))moved++
	                    else if(arm=="t6p" && hex($$2)>hex(entry) && hex($$2)<hex(entry)+hex(oldlen) &&
	                            hex($$5)>hex(entry) && hex($$5)<hex(entry)+hex(newlen)){
	                        opt++
	                        crosses+=substr($$2,1,2)!=substr($$5,1,2)
	                        spans+=int((hex($$2)+hex($$3)-1)/65536)!=int((hex($$5)+hex($$6)-1)/65536)
	                    }else exit 1
	                }
	                if($$1 in want){
	                    if(seen[$$1]++ || substr($$2,1,2)==substr($$5,1,2) || substr($$5,1,2)!=substr(entry,1,2) ||
	                       hex($$5)+hex($$6)>hex(entry))exit 1
	                    selected++
	                }
	                if(arm=="t6p" && $$1~/^_ZL/){
	                    fn=substr($$1,4); size=fn+0; sub(/^[0-9]+/,"",fn); fn=substr(fn,1,size)
	                    if(fn in want){
	                        if(private_seen[fn]++ || hex($$5)<hex("700000") || hex($$5)+hex($$6)>hex("720000"))exit 1
	                        if(fn~/^wf_(t1s_update_kind|t1s_lookup_ro|unregister_define)$$/){
	                            if(substr($$2,1,2)!~/^7[78]$$/ || substr($$5,1,2)!="71")exit 1
	                            packed++
	                        }else if($$2""!=$$5"")exit 1
	                        priv++
	                        print p,arm,"opt/" fn,$$2,$$5,$$3 >> "match/sites.tsv"
	                    }
	                    if(fn=="wf_opt_cli_take" || fn=="wf_opt_init_cold"){
	                        if($$2""!=$$5"" || substr($$5,1,2)!=(fn=="wf_opt_cli_take"?"70":"71"))exit 1
	                        startup++
	                        print p,arm,"opt/" fn,$$2,$$5,$$3 >> "match/sites.tsv"
	                    }
	                }
	                if($$1 in want || $$1~/^wf_(handle_directive|if_short|warp_inactive_if|warp_directive_line|skip_dir_line_end_fast|try_eval_if_flat)$$/)
	                    print p,arm,$$1,$$2,$$5,$$3 >> "match/sites.tsv"
	            }
	            END {if(selected!=11 || moved!=204 || count!=2426)exit 1
	                 if(arm=="t6p" && (priv!=11 || packed!=3 || startup!=2))exit 1
	                 print p,arm,base,entry,count,moved,selected,cores,oldlen,newlen,opt,crosses,spans,digest}
	        ' t6p/selected - >> match/audit.tsv
	    done
	    cmp "$$tmp/t5s.direct" "$$tmp/t5p.direct"
	    cmp "$$tmp/t6s.direct" "$$tmp/t6p.direct"
	done
	sha256sum match/{audit,sites}.tsv
