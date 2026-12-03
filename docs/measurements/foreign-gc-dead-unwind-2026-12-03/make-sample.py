from pathlib import Path
import ctypes

lib = ctypes.CDLL('libzstd.so.1')
lib.ZSTD_compress.argtypes = [ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_size_t, ctypes.c_int]
lib.ZSTD_compress.restype = ctypes.c_size_t
plain = b"unwind tables test 0123456789\n" * 557 + bytes(range(256))
out = ctypes.create_string_buffer(len(plain) + 128)
n = lib.ZSTD_compress(out, len(out), plain, len(plain), 3)
assert n == 300
Path('sample.zst').write_bytes(out.raw[:n])
