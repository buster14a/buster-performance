#!/usr/bin/env python3
import argparse
import os
import struct
import sys

ELF64_EHDR_FMT = "<16sHHIQQQIHHHHHH"
ELF64_SHDR_FMT = "<IIQQQQIIQQ"
ELF64_SYM_FMT = "<IBBHQQ"
ELF64_RELA_FMT = "<QQq"

SHT_NULL = 0
SHT_PROGBITS = 1
SHT_SYMTAB = 2
SHT_STRTAB = 3
SHT_RELA = 4
SHT_NOBITS = 8
SHT_SYMTAB_SHNDX = 18

SHF_EXECINSTR = 0x4
SHF_GROUP = 0x200
SHN_XINDEX = 0xFFFF


def parse_elf64(buf):
    ehdr_sz = struct.calcsize(ELF64_EHDR_FMT)
    if len(buf) < ehdr_sz or buf[:4] != b"\x7fELF" or buf[4] != 2 or buf[5] != 1:
        raise ValueError("not little-endian ELF64")
    ehdr = list(struct.unpack_from(ELF64_EHDR_FMT, buf, 0))
    e_shoff = ehdr[6]
    e_shentsize = ehdr[11]
    e_shnum = ehdr[12]
    e_shstrndx = ehdr[13]
    shdr_sz = struct.calcsize(ELF64_SHDR_FMT)
    if e_shentsize != shdr_sz:
        raise ValueError(f"unexpected shdr size {e_shentsize}")
    if e_shnum == 0 and e_shoff != 0:
        first_shdr = struct.unpack_from(ELF64_SHDR_FMT, buf, e_shoff)
        e_shnum = first_shdr[5]
    if e_shnum == 0:
        raise ValueError("no sections")
    shdrs = [
        list(struct.unpack_from(ELF64_SHDR_FMT, buf, e_shoff + i * e_shentsize))
        for i in range(e_shnum)
    ]
    if e_shstrndx == SHN_XINDEX:
        e_shstrndx = shdrs[0][6]
    str_off, str_sz = shdrs[e_shstrndx][4], shdrs[e_shstrndx][5]
    shstr = buf[str_off:str_off + str_sz]

    def sec_name(sh_name):
        end = shstr.find(b"\x00", sh_name)
        if end < 0:
            end = len(shstr)
        return shstr[sh_name:end].decode("utf-8", errors="replace")

    return ehdr, shdrs, [sec_name(s[0]) for s in shdrs]


def pick_text_section(shdrs, names, min_size, prefer_non_group=True):
    candidates = []
    for idx, (s, name) in enumerate(zip(shdrs, names)):
        sh_type, sh_flags, sh_size = s[1], s[2], s[5]
        if sh_type != SHT_PROGBITS:
            continue
        if not (sh_flags & SHF_EXECINSTR):
            continue
        if not (name == ".text" or name.startswith(".text.")):
            continue
        if sh_size < min_size:
            continue
        is_group = bool(sh_flags & SHF_GROUP)
        is_exact_text = 0 if name == ".text" else 1
        group_rank = (1 if is_group else 0) if prefer_non_group else 0
        candidates.append((group_rank, is_exact_text, -sh_size, idx))
    if not candidates:
        raise ValueError(f"no suitable .text* section with sh_size >= {min_size}")
    candidates.sort()
    return candidates[0][3]


def reloc_covered_ranges(buf, shdrs, target_shndx):
    covered = []
    rela_sz = struct.calcsize(ELF64_RELA_FMT)
    for s in shdrs:
        sh_type, sh_offset, sh_size, sh_info, sh_entsize = s[1], s[4], s[5], s[7], s[9]
        if sh_type == SHT_RELA and sh_info == target_shndx:
            step = sh_entsize if sh_entsize else rela_sz
            n = sh_size // step
            for i in range(n):
                r_offset, _, _ = struct.unpack_from(ELF64_RELA_FMT, buf, sh_offset + i * step)
                covered.append((r_offset, r_offset + 8))
    return covered


def find_unrelocated_offset(sh_size, covered):
    for off in range(sh_size - 1, -1, -1):
        bad = False
        for lo, hi in covered:
            if lo <= off < hi:
                bad = True
                break
        if not bad:
            return off
    raise ValueError("every byte in chosen text section is covered by relocations")


def mutate_exact(buf):
    ehdr, shdrs, names = parse_elf64(buf)
    for min_sz in (8, 1):
        try:
            shndx = pick_text_section(shdrs, names, min_sz, prefer_non_group=False)
            covered = reloc_covered_ranges(buf, shdrs, shndx)
            rel_off = find_unrelocated_offset(shdrs[shndx][5], covered)
            file_off = shdrs[shndx][4] + rel_off
            out = bytearray(buf)
            out[file_off] ^= 0x01
            return bytes(out), f"section={names[shndx]} shndx={shndx} rel_off={rel_off} file_off={file_off}"
        except ValueError:
            continue
    raise ValueError("failed to find any un-relocated .text* byte")


def mutate_grow(buf, grow_bytes):
    ehdr, shdrs, names = parse_elf64(buf)
    shndx = pick_text_section(shdrs, names, 1, prefer_non_group=True)
    s = shdrs[shndx]
    old_off = s[4]
    old_sz = s[5]
    old_end = old_off + old_sz
    new_sz = old_sz + grow_bytes

    max_align = 64
    for idx, sec in enumerate(shdrs):
        if idx != shndx and sec[4] >= old_end and sec[1] != SHT_NULL and sec[8] > max_align and sec[8] <= 4096:
            # Keep power-of-two alignments up to 4096 intact.
            if (sec[8] & (sec[8] - 1)) == 0:
                max_align = sec[8]
    if ehdr[6] >= old_end:
        max_align = max(max_align, 64)

    shift = ((grow_bytes + max_align - 1) // max_align) * max_align
    pad_bytes = shift - grow_bytes

    new_buf = bytearray()
    new_buf.extend(buf[:old_end])
    new_buf.extend(b"\x90" * grow_bytes)
    if pad_bytes:
        new_buf.extend(b"\x00" * pad_bytes)
    new_buf.extend(buf[old_end:])

    # Update ehdr e_shoff if after old_end.
    e_shoff = ehdr[6]
    if e_shoff >= old_end:
        e_shoff += shift
        ehdr[6] = e_shoff
        struct.pack_into(ELF64_EHDR_FMT, new_buf, 0, *ehdr)

    # Read symtab_shndx table if present (before updating shdrs offsets, using new_buf).
    sym_shndx_tbl = None
    for sec in shdrs:
        if sec[1] == SHT_SYMTAB_SHNDX:
            off = sec[4] + (shift if sec[4] >= old_end else 0)
            cnt = sec[5] // 4
            sym_shndx_tbl = list(struct.unpack_from(f"<{cnt}I", new_buf, off))
            break

    # Update section headers in shdrs and write back into new_buf.
    shdr_sz = struct.calcsize(ELF64_SHDR_FMT)
    for idx, sec in enumerate(shdrs):
        if idx == shndx:
            sec[5] = new_sz
        elif sec[4] >= old_end:
            sec[4] += shift
        struct.pack_into(ELF64_SHDR_FMT, new_buf, e_shoff + idx * shdr_sz, *sec)

    # Extend last symbol in shndx that ended at old_sz (if any) so symbol size matches.
    sym_sz = struct.calcsize(ELF64_SYM_FMT)
    for sec in shdrs:
        if sec[1] == SHT_SYMTAB:
            soff, ssz, entsz = sec[4], sec[5], sec[9]
            step = entsz if entsz else sym_sz
            n = ssz // step
            for i in range(n):
                sym = list(struct.unpack_from(ELF64_SYM_FMT, new_buf, soff + i * step))
                st_shndx = sym[3]
                if st_shndx == SHN_XINDEX and sym_shndx_tbl is not None:
                    st_shndx = sym_shndx_tbl[i]
                if st_shndx == shndx and sym[5] > 0 and sym[4] + sym[5] == old_sz:
                    sym[5] += grow_bytes
                    struct.pack_into(ELF64_SYM_FMT, new_buf, soff + i * step, *sym)

    return bytes(new_buf), f"section={names[shndx]} shndx={shndx} old_sz={old_sz} new_sz={new_sz} shift={shift}"


def main():
    p = argparse.ArgumentParser()
    p.add_argument("src")
    p.add_argument("dst")
    p.add_argument("--grow", type=int, default=0)
    args = p.parse_args()
    with open(args.src, "rb") as f:
        buf = f.read()
    if args.grow > 0:
        out, info = mutate_grow(buf, args.grow)
    else:
        out, info = mutate_exact(buf)
    with open(args.dst, "wb") as f:
        f.write(out)
    print(info)


if __name__ == "__main__":
    main()
