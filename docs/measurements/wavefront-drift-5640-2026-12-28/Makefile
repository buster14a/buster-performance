# Offline replay. Work below build/, including restored evidence.
SHELL := /bin/bash
.SHELLFLAGS := -euo pipefail -c
CC := clang
CFLAGS := -std=c17 -O2 -Wall -Wextra -Werror -pedantic
LDLIBS := -lm
export LC_ALL := C
export GIT_NO_LAZY_FETCH := 1

.PHONY: replay check verify
replay: verify build/cold build/stages
	build/cold
	build/stages

verify: build/ready
	sha256sum --quiet -c inputs.sha256
	grep -Fx 'f5c688ed1c73c45ebcfc4b0223b01cafbb2042d4a0ac5ba725e2fb1113a452c6  base' ../wavefront-5825-remove-hdr-cache-2026-12-22/binaries.sha256 >/dev/null
	grep -Eq '^f5c688ed1c73c45ebcfc4b0223b01cafbb2042d4a0ac5ba725e2fb1113a452c6  .*/base-0$$' ../wavefront-file-scope-ledger-2026-12-22/enum-ab-9700x/queue.log

build/cold: samples.h
build/stages: counters.h
build/tests: cold.c stages.c samples.h counters.h

check: replay build/tests
	build/tests
	for table in tables/*.tsv; do cmp "$$table" "build/$${table##*/}"; done
	@echo 'All published tables reproduced.'

build/%: %.c common.h | build
	$(CC) $(CFLAGS) $< -o $@ $(LDLIBS)

build:
	mkdir -p $@

# Blob IDs and the raw tree's source commit come from the owning ARCHIVED.tsv.
build/ready: Makefile sweeps.tsv pairs.tsv | build
	git cat-file -e 755d46771d845c841bcac43add99db704d3e7d5f^{commit} || { echo 'Missing archived samples. See README.md for history requirements.' >&2; exit 1; }
	mkdir -p build/enum
	tar -xJf ../wavefront-file-scope-ledger-2026-12-22/enum-ab-9700x/raw.tar.xz -C build/enum
	while read -r id manifest; do \
	    src=../$${manifest%/*}; dst=build/$$id; mkdir -p "$$dst/raw"; \
	    test "$$(sha256sum < "../$$manifest" | cut -c1-16)" = "$$id"; \
	    case $$id in \
	        cf970ba8dab242c6) git cat-file blob e9b37277721b1acd4d1567dffeb047839db0237f | tar -xJf - -C "$$dst" raw ;; \
	        dfd8c42dbc82e8e6) git cat-file blob 5d117a7cd4a8685b7ace947880d057417ed4cc7d | tar -xJf - -C "$$dst" raw ;; \
	        66e8159c45c27a67) git cat-file blob 7e78b3faccdd5097242abe770a4b1193cbf91b58 | tar -xJf - -C "$$dst" raw ;; \
	        a9de58df6f3174cc|5a96ed1ae3fd4fdf) git -C ../../.. archive "47c72e5ee1fb89b229afdaebbc7e3c63a9a07c33:docs/measurements/$${manifest%/*}" raw | tar -xf - -C "$$dst" ;; \
	        672be6406d703dac) cp "$$src"/results/raw/*.raw "$$dst/raw/" ;; \
	        49f19a502b9c8645) git cat-file blob 503e075b790749d771093a369790b3041179b733 | tar -xJf - -C "$$dst" raw ;; \
	        fc9e84ef8d66f7a2) git cat-file blob 4876a2ea2da9f5f0d1ed5a46d754815b375026b8 | tar -xJf - -C "$$dst" raw ;; \
	        eeb09036601e9037) git cat-file blob 7a4621d325c77d2fb41d2642b6fe6e2761af1803 | tar -xJf - -C "$$dst" raw ;; \
	        a762e86862717686) git cat-file blob 4235104bd1b4a1b0911510debd3520ec654914b5 | tar -xJf - -C "$$dst" raw ;; \
	        64037b9b36656297) git cat-file blob a656eb666df377ac2ac9a54a6902decf7470a988 | tar -xJf - -C "$$dst" raw ;; \
	        788cc3b9bb48d449) git -C ../../.. archive "755d46771d845c841bcac43add99db704d3e7d5f:docs/measurements/$${manifest%/*}" raw | tar -xf - -C "$$dst" ;; \
	        9a08f4d4dc854eaa) tar -xzf "$$src/raw.tgz" -C "$$dst" --strip-components=1 results/raw ;; \
	        c92ee8efab4e951d|207857432a2ce371|1de5c449bd99b180|ca99a7e21779d207|fd372b590c2b6f0a) for a in "$$src"/raw-*.tar.xz; do tar -xJf "$$a" -C "$$dst/raw"; done ;; \
	        733a1fc9e981ec0e) continue ;; \
	        *) if test -f "$$src/raw.tar.xz"; then tar -xJf "$$src/raw.tar.xz" -C "$$dst" raw; else cp "$$src"/raw/*.raw "$$dst/raw/"; fi ;; \
	    esac; \
	done < <(cat sweeps.tsv pairs.tsv)
	touch $@
