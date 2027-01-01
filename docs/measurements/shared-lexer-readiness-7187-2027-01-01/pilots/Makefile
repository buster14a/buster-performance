# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Run in a new directory, STOCK=/absolute/path/to/the/stock/wf_bench
SHELL := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c
export LC_ALL := C
here := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))

.PHONY: replay
replay:
	test -x "$(STOCK)"
	sha=$$(awk '$$2=="tools/stock" {print $$1}' "$(here)../build/tools.sha256"); \
	    echo "$$sha  $(STOCK)" | sha256sum --quiet -c -
	mkdir parts
	@cd "$(here)" && for f in trial?/*-probe.txt; do \
	   echo "Checking $$f"; dir="$(CURDIR)/parts/$${f%.txt}"; mkdir -p "$$dir"; \
	   awk -v dir="$$dir/" '/^### / {if ($$2 !~ /^[A-Za-z0-9._-]+[.](raw|err)$$/ || seen[$$2]++ || NF!=4) exit 2; \
	            if (file) close(file); file=dir $$2; print substr($$3,8) "  " $$2; next} \
	            {print >file}' "$$f" >"$$dir/index"; \
	   (cd "$$dir"; sha256sum --quiet -c index); \
	done
	test "$$(find parts -name '*.err' | wc -l)" = 440
	test "$$(find parts -name '*.raw' | wc -l)" = 440
	@cd "$(here)" && for f in trial?/*-time/*.raw; do \
	    read -r tag sets reps tail < "$$f"; test "$$tag" = both-orders; \
	    echo "$$f"; "$(STOCK)" --pair --both-orders --copies "$${sets#sets=}" --reps "$${reps#rounds=}" --core-cycles --read-raw "$$f" | grep '^both-orders |'; \
	done >"$(CURDIR)/read.log"
	test "$$(grep -c '^trial' read.log)" = 45
	test "$$(grep -c '^both-orders |' read.log)" = 90
	if test -f "$(here)stock.log";then cmp read.log "$(here)stock.log";fi
