# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
export LC_ALL := C
.DEFAULT_GOAL := replay
.PHONY: replay inventory pairs
replay: inventory pairs traced
inventory:
	@find . -type f ! -path ./SHA256SUMS -printf '%P\n' | sort | cmp - <(cut -c67- SHA256SUMS)
	@sha256sum --quiet -c SHA256SUMS
pairs:
	@bash offline.sh
.PHONY: traced
traced:
	@$(MAKE) --no-print-directory -C trace baseline replay
	@bash join.sh
