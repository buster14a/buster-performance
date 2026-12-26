"""Runs a macOS arm64 executable under Unicorn, with a small stand-in for libSystem, and counts what it executes.

  mac_run.py IMAGE [--count OUT.json] -- ARGV...

Only the calls behind `jolt build` and jolt's compute benchmark are there. Instructions are the image's own: a call into
the stand-in counts as nothing, so two compilers' code for one program is compared and the library isn't.
"""
import hashlib, json, os, struct, sys
import capstone
from unicorn import Uc, UC_ARCH_ARM64, UC_MODE_ARM, UC_HOOK_BLOCK, UC_HOOK_CODE, UC_PROT_ALL
from unicorn import arm64_const as A

STUBS, HEAP, STACK = 0x2_0000_0000, 0x3_0000_0000, 0x7_0000_0000
HEAP_SIZE, STACK_SIZE = 1 << 30, 16 << 20
PAGE = 16384
X = [getattr(A, f"UC_ARM64_REG_X{i}") for i in range(29)]
D = [getattr(A, f"UC_ARM64_REG_D{i}") for i in range(8)]


class Exit(Exception):
    pass


class Mac:
    def __init__(self, path, argv):
        self.uc = uc = Uc(UC_ARCH_ARM64, UC_MODE_ARM)
        cp = uc.reg_read(A.UC_ARM64_REG_CPACR_EL1)
        uc.reg_write(A.UC_ARM64_REG_CPACR_EL1, cp | 3 << 20)
        self.image = image = open(path, "rb").read()
        magic, cpu, _, kind, count, _, _, _ = struct.unpack_from("<8I", image)
        assert (magic, cpu, kind) == (0xFEEDFACF, 0x0100000C, 2), "not an arm64 executable"
        at, self.segments, fixups, entry = 32, [], None, None
        self.text = None
        for _ in range(count):
            cmd, size = struct.unpack_from("<2I", image, at)
            if cmd == 0x19:
                name, addr, vm, off, fs, _, prot, sections = struct.unpack_from("<16s4Q2iI", image, at + 8)
                name = name.rstrip(b"\0").decode()
                self.segments.append((name, addr, vm, off, fs))
                if name != "__PAGEZERO" and vm:
                    uc.mem_map(addr, (vm + PAGE - 1) & -PAGE, UC_PROT_ALL)
                    uc.mem_write(addr, image[off:off + fs])
                for s in range(sections):
                    sect, _, saddr, ssize = struct.unpack_from("<16s16s2Q", image, at + 72 + 80 * s)
                    if sect.rstrip(b"\0") == b"__text":
                        self.text = (saddr, ssize)
            elif cmd == 0x80000034:
                fixups = struct.unpack_from("<2I", image, at + 8)
            elif cmd == 0x80000028:
                entry = struct.unpack_from("<Q", image, at + 8)[0]
            at += size
        self.base = next(a for n, a, *_ in self.segments if n == "__TEXT")
        self.entry = self.base + entry
        uc.mem_map(STUBS, 1 << 20, UC_PROT_ALL)
        uc.mem_map(HEAP, HEAP_SIZE, UC_PROT_ALL)
        uc.mem_map(STACK, STACK_SIZE, UC_PROT_ALL)
        self.heap = HEAP + 64
        self.imports = []
        self.bind(*fixups)
        self.errno = self.alloc(16)
        self.files = {}
        self.blocks = {}
        self.out = b""
        sp = STACK + STACK_SIZE - 65536
        args = []
        for a in argv:
            p = self.alloc(len(a.encode()) + 1)
            uc.mem_write(p, a.encode() + b"\0")
            args.append(p)
        table = self.alloc(8 * len(args) + 8)
        uc.mem_write(table, struct.pack(f"<{len(args) + 1}Q", *args, 0))
        uc.reg_write(A.UC_ARM64_REG_SP, sp)
        uc.reg_write(X[0], len(args))
        uc.reg_write(X[1], table)
        self.stop = STUBS + (1 << 20) - 16
        uc.reg_write(A.UC_ARM64_REG_LR, self.stop)
        self.failure = None
        uc.hook_add(UC_HOOK_CODE, self.stub, begin=STUBS, end=STUBS + (1 << 20) - 1)
        uc.hook_add(UC_HOOK_BLOCK, self.block, begin=self.text[0], end=self.text[0] + self.text[1] - 1)

    def alloc(self, n):
        p = self.heap
        self.heap += (n + 15) & -16
        assert self.heap < HEAP + HEAP_SIZE, "the stand-in's heap is full"
        return p

    def bind(self, off, size):
        """Chained fixups, as jolt and ld64.lld -fixup_chains write them: format 1 imports, 64-bit pointers."""
        d = self.image[off:off + size]
        _, starts, imports, symbols, count, fmt, _ = struct.unpack_from("<7I", d)
        assert fmt == 1 or count == 0
        for i in range(count):
            v = struct.unpack_from("<I", d, imports + 4 * i)[0]
            s = symbols + (v >> 9)
            self.imports.append(d[s + 1:d.index(b"\0", s)].decode())
            self.uc.mem_write(STUBS + 16 * i, struct.pack("<I", 0xD65F03C0))
        for seg in range(struct.unpack_from("<I", d, starts)[0]):
            o = struct.unpack_from("<I", d, starts + 4 + 4 * seg)[0]
            if not o:
                continue
            o += starts
            _, page_size, fmt, seg_off, _, pages = struct.unpack_from("<IHHQIH", d, o)
            for p in range(pages):
                start = struct.unpack_from("<H", d, o + 22 + 2 * p)[0]
                if start == 0xFFFF:
                    continue
                at = self.base + seg_off + p * page_size + start
                while True:
                    v = struct.unpack("<Q", self.uc.mem_read(at, 8))[0]
                    if v >> 63:
                        value = STUBS + 16 * (v & 0xFFFFFF) + (v >> 24 & 0xFF)
                    else:
                        value = (v & (1 << 36) - 1) + (self.base if fmt == 6 else 0)
                    self.uc.mem_write(at, struct.pack("<Q", value))
                    step = v >> 51 & 0xFFF
                    if not step:
                        break
                    at += 4 * step

    def block(self, uc, address, size, _):
        key = (address, size)
        self.blocks[key] = self.blocks.get(key, 0) + 1

    def x(self, i):
        return self.uc.reg_read(X[i])

    def w(self, i):
        v = self.uc.reg_read(X[i]) & 0xFFFFFFFF
        return v - (1 << 32) if v >> 31 else v

    def string(self, p):
        out = b""
        while True:
            part = bytes(self.uc.mem_read(p + len(out), 64 - (p + len(out)) % 64))
            if b"\0" in part:
                return out + part[:part.index(b"\0")]
            out += part

    def fail(self, e):
        self.uc.mem_write(self.errno, struct.pack("<i", 35 if e == 11 else e))
        return -1

    def stat(self, get, to):
        try:
            s = get()
        except OSError as e:
            return self.fail(e.errno)
        self.uc.mem_write(to, struct.pack("<iiqi28xqq32xq40x", s.st_dev & 0x7FFFFFFF, s.st_mode | (s.st_nlink & 0x7FFF) << 16,
                                          s.st_ino, s.st_uid, int(s.st_mtime), 0, s.st_size))
        return 0

    def format(self, fmt, args):
        """printf's text. A variadic argument is an 8-byte slot on the stack, as Darwin passes it."""
        out, i = b"", 0
        while i < len(fmt):
            if fmt[i:i + 1] != b"%":
                out += fmt[i:i + 1]
                i += 1
                continue
            j = i + 1
            while chr(fmt[j]) not in "diuxcsf%":
                j += 1
            kind, spec = chr(fmt[j]), fmt[i:j].replace(b"l", b"").decode()
            if kind == "%":
                out += b"%"
            else:
                raw = bytes(self.uc.mem_read(args, 8))
                args += 8
                v = struct.unpack("<q" if fmt[i:j].count(b"l") else "<i4x", raw)[0] if kind != "f" else struct.unpack("<d", raw)[0]
                if kind == "s":
                    out += self.string(struct.unpack("<Q", raw)[0])
                elif kind == "c":
                    out += bytes([v & 255])
                else:
                    out += (spec + ("d" if kind == "i" else kind) % () if False else spec + ("d" if kind in "iu" else kind)).__mod__(v).encode()
            i = j + 1
        return out

    def stub(self, uc, address, size, _):
        if address == self.stop:
            uc.emu_stop()
            return
        name = self.imports[(address - STUBS) // 16]
        name = name.removeprefix("darwin_")
        try:
            r = getattr(self, "f_" + name)()
        except Exit:
            uc.emu_stop()
            return
        except Exception as e:  # a callback can't raise through the emulator
            self.failure = f"{name}: {e!r}"
            uc.emu_stop()
            return
        if r is not None:
            uc.reg_write(X[0], r & (1 << 64) - 1)

    def f_calloc(self): return self.alloc(self.x(0) * self.x(1))
    def f_free(self): return None
    def f_bzero(self): self.uc.mem_write(self.x(0), b"\0" * self.x(1))
    def f_memcpy(self): self.uc.mem_write(self.x(0), bytes(self.uc.mem_read(self.x(1), self.x(2))))
    f_memmove = f_memcpy
    def f_memset(self): self.uc.mem_write(self.x(0), bytes([self.x(1) & 255]) * self.x(2))

    def f_memcmp(self):
        a, b = bytes(self.uc.mem_read(self.x(0), self.x(2))), bytes(self.uc.mem_read(self.x(1), self.x(2)))
        return (a > b) - (a < b)

    def f_memchr(self):
        i = bytes(self.uc.mem_read(self.x(0), self.x(2))).find(bytes([self.x(1) & 255]))
        return self.x(0) + i if i >= 0 else 0

    def f_strlen(self): return len(self.string(self.x(0)))

    def f_strcmp(self):
        a, b = self.string(self.x(0)), self.string(self.x(1))
        return (a > b) - (a < b)

    def f_strchr(self):
        s, ch = self.string(self.x(0)) + b"\0", self.x(1) & 255
        i = s.find(bytes([ch]))
        return self.x(0) + i if i >= 0 else 0

    def f_strrchr(self):
        i = self.string(self.x(0)).rfind(bytes([self.x(1) & 255]))
        return self.x(0) + i if i >= 0 else 0

    def f_strtod(self):
        s = self.string(self.x(0))
        n = 0
        while n < len(s) and chr(s[n]) in "0123456789.eE+-":
            n += 1
        while n:
            try:
                v = float(s[:n])
                break
            except ValueError:
                n -= 1
        self.uc.mem_write(self.x(1), struct.pack("<Q", self.x(0) + n))
        self.uc.reg_write(D[0], struct.unpack("<Q", struct.pack("<d", v))[0])

    def f_atoi(self): return int(self.string(self.x(0)))

    def f_printf(self):
        self.out += self.format(self.string(self.x(0)), self.uc.reg_read(A.UC_ARM64_REG_SP))
        return 0

    def f_dprintf(self):
        text = self.format(self.string(self.x(1)), self.uc.reg_read(A.UC_ARM64_REG_SP))
        os.write(self.w(0), text)
        return len(text)

    def f_snprintf(self):
        text = self.format(self.string(self.x(2)), self.uc.reg_read(A.UC_ARM64_REG_SP))
        if self.x(1):
            self.uc.mem_write(self.x(0), text[:self.x(1) - 1] + b"\0")
        return len(text)

    def f_puts(self): self.out += self.string(self.x(0)) + b"\n"; return 0
    def f_exit(self): raise Exit
    def f__setjmp(self): return 0
    def f___error(self): return self.errno
    def f_strerror(self):
        s = os.strerror(self.w(0)).encode() + b"\0"
        p = self.alloc(len(s))
        self.uc.mem_write(p, s)
        return p
    def f_clock_gettime_nsec_np(self): return 0
    def f_CC_SHA256(self): self.uc.mem_write(self.x(2), hashlib.sha256(bytes(self.uc.mem_read(self.x(0), self.x(1) & 0xFFFFFFFF))).digest()); return self.x(2)
    def f___stack_chk_fail(self): raise RuntimeError("stack check")

    def f_open(self):
        try:
            return os.open(self.string(self.x(0)), os.O_RDONLY)
        except OSError as e:
            return self.fail(e.errno)

    def f_read(self):
        b = os.read(self.w(0), self.x(2))
        self.uc.mem_write(self.x(1), b)
        return len(b)

    def f_write(self): return os.write(self.w(0), bytes(self.uc.mem_read(self.x(1), self.x(2))))
    def f_close(self): os.close(self.w(0)); return 0
    def f_fstat(self): fd, to = self.w(0), self.x(1); return self.stat(lambda: os.fstat(fd), to)
    def f_stat(self): p, to = self.string(self.x(0)), self.x(1); return self.stat(lambda: os.stat(p), to)
    def f_lstat(self): p, to = self.string(self.x(0)), self.x(1); return self.stat(lambda: os.lstat(p), to)

    def f_mkstemp(self):
        p = self.string(self.x(0))
        q = p[:-6] + os.urandom(3).hex().encode()
        self.uc.mem_write(self.x(0), q)
        return os.open(q, os.O_RDWR | os.O_CREAT | os.O_EXCL, 0o600)

    def f_fchmod(self): os.fchmod(self.w(0), self.w(1) & 0o777); return 0
    def f_umask(self): return os.umask(self.w(0) & 0o777)
    def f_rename(self): os.rename(self.string(self.x(0)), self.string(self.x(1))); return 0
    def f_unlink(self): os.unlink(self.string(self.x(0))); return 0

    def run(self):
        self.uc.emu_start(self.entry, self.stop)
        if self.failure:
            sys.exit(f"mac_run: {self.failure}")
        sys.stdout.write(self.out.decode())
        return self.w(0)

    def summary(self):
        """Executed instructions by what they do, from each block's count and its disassembly."""
        md = capstone.Cs(capstone.CS_ARCH_ARM64, capstone.CS_MODE_ARM)
        total = {"instructions": 0, "loads": 0, "stores": 0, "stack loads": 0, "stack stores": 0, "moves": 0, "branches": 0, "calls": 0}
        for (at, size), n in self.blocks.items():
            for i in md.disasm(bytes(self.uc.mem_read(at, size)), at):
                m = i.mnemonic
                total["instructions"] += n
                stack = "[sp" in i.op_str or "[x29" in i.op_str
                if m.startswith("ld"):
                    total["loads"] += n
                    total["stack loads"] += n * stack
                elif m.startswith("st"):
                    total["stores"] += n
                    total["stack stores"] += n * stack
                elif m in ("mov", "movz", "movk", "movn", "fmov"):
                    total["moves"] += n
                elif m in ("bl", "blr"):
                    total["calls"] += n
                elif m[0] == "b" and m not in ("bic", "bfi", "bfxil", "bics", "bfm") or m in ("cbz", "cbnz", "tbz", "tbnz", "ret"):
                    total["branches"] += n
        total["code bytes"] = self.text[1]
        return total


def main():
    split = sys.argv.index("--")
    mac = Mac(sys.argv[1], sys.argv[split + 1:])
    status = mac.run()
    if "--count" in sys.argv[:split]:
        print(json.dumps(mac.summary()), file=open(sys.argv[sys.argv.index("--count") + 1], "w"))
    return status


if __name__ == "__main__":
    sys.exit(main())
