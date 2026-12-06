#!/bin/bash
# The default LDFLAGS of three distributions' package builds, linked by lld and by link-foreign through clang.
cd "$(dirname "$0")"
P=$PWD
source <(sed -n '/^probe()/,/^}/p' probe.sh)
probe arch_makepkg main.o lib.o -Wl,-O1 -Wl,--sort-common -Wl,--as-needed -Wl,-z,relro -Wl,-z,now -Wl,-z,pack-relative-relocs
probe fedora_like main.o lib.o -Wl,-z,relro -Wl,--as-needed -Wl,-z,pack-relative-relocs -Wl,-z,now -Wl,--build-id=sha1
probe debian_hardened main.o lib.o -Wl,-z,relro -Wl,-z,now
probe ubuntu_default main.o lib.o -Wl,-Bsymbolic-functions -Wl,-z,relro
probe cmake_rdynamic main.o lib.o -rdynamic
probe meson_asneeded main.o lib.o -Wl,--as-needed -Wl,--no-undefined
