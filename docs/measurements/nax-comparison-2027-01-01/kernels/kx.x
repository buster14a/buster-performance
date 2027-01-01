import libc

#linkid atoi
fn c_atoi(anyptr s):i32

type body_t = struct {
    f64 x
    f64 y
    f64 z
    f64 vx
    f64 vy
    f64 vz
    f64 mass
}

#inline always
fn get_i32(ptr<i32> p, i32 i):i32 {
    return *((p as anyptr as int + (i as int) * 4) as anyptr as ptr<i32>)
}

#inline always
fn put_i32(ptr<i32> p, i32 i, i32 v) {
    *((p as anyptr as int + (i as int) * 4) as anyptr as ptr<i32>) = v
}

#inline always
fn get_f64(ptr<f64> p, i32 i):f64 {
    return *((p as anyptr as int + (i as int) * 8) as anyptr as ptr<f64>)
}

#inline always
fn put_f64(ptr<f64> p, i32 i, f64 v) {
    *((p as anyptr as int + (i as int) * 8) as anyptr as ptr<f64>) = v
}

#inline always
fn get_u8(ptr<u8> p, i32 i):u8 {
    return *((p as anyptr as int + (i as int) * 1) as anyptr as ptr<u8>)
}

#inline always
fn put_u8(ptr<u8> p, i32 i, u8 v) {
    *((p as anyptr as int + (i as int) * 1) as anyptr as ptr<u8>) = v
}

#inline always
fn body(ptr<body_t> p, i32 i):ptr<body_t> {
    return (p as anyptr as int + (i as int) * 56) as anyptr as ptr<body_t>
}

#inline never
fn fib(i32 n):i32 {
    if n < 2 {
        return n
    }
    return fib(n - 1) + fib(n - 2)
}

#inline never
fn digits(u32 n):u32 {
    u32 s = 0
    for u32 i = 0; i < n; i += 1 {
        u32 x = i
        for x != 0 {
            s += x % 10
            x = x / 10
        }
    }
    return s
}

#inline never
fn maxsum(ptr<i32> a, i32 n, i32 rounds):i64 {
    i64 s = 0
    for i32 r = 0; r < rounds; r += 1 {
        i32 m = 0
        for i32 i = 0; i < n; i += 1 {
            i32 v = get_i32(a, i) ^ r
            if v > m {
                m = v
            }
        }
        s += m as i64
    }
    return s
}

#inline never
fn scale(ptr<i32> a, ptr<i32> k, i32 n, i32 rounds, i32 w):i32 {
    i32 s = 0
    for i32 r = 0; r < rounds; r += 1 {
        for i32 i = 0; i < n; i += 1 {
            s += get_i32(a, i) * *k + (w * 3 + (w >> 2))
        }
    }
    return s
}

#inline never
fn common(ptr<i32> a, i32 n, i32 rounds):i32 {
    i32 s = 0
    for i32 r = 0; r < rounds; r += 1 {
        for i32 i = 1; i < n; i += 1 {
            s += (get_i32(a, i) + get_i32(a, i - 1)) * (get_i32(a, i) + get_i32(a, i - 1)) ^ (get_i32(a, i) + get_i32(a, i - 1))
        }
    }
    return s
}

#inline never
fn matmul(ptr<f64> a, ptr<f64> b, ptr<f64> c, i32 n) {
    for i32 i = 0; i < n; i += 1 {
        for i32 j = 0; j < n; j += 1 {
            f64 s = 0.0
            for i32 k = 0; k < n; k += 1 {
                s += get_f64(a, i * n + k) * get_f64(b, k * n + j)
            }
            put_f64(c, i * n + j, s)
        }
    }
}

#inline never
fn sieve(ptr<u8> f, i32 n):i32 {
    for i32 i = 0; i < n; i += 1 {
        put_u8(f, i, 1)
    }
    i32 c = 0
    for i32 i = 2; i < n; i += 1 {
        if get_u8(f, i) != 0 {
            c += 1
            for i32 j = i + i; j < n; j += i {
                put_u8(f, j, 0)
            }
        }
    }
    return c
}

#inline never
fn collatz(u64 n):u64 {
    u64 best = 0
    for u64 i = 1; i < n; i += 1 {
        u64 x = i
        u64 c = 0
        for x != 1 {
            if (x & 1) != 0 {
                x = x * 3 + 1
            } else {
                x = x >> 1
            }
            c += 1
        }
        if c > best {
            best = c
        }
    }
    return best
}

#inline never
fn fnv(ptr<u8> p, i32 n, i32 rounds):u32 {
    u32 h = 2166136261
    for i32 r = 0; r < rounds; r += 1 {
        for i32 i = 0; i < n; i += 1 {
            h = (h ^ (get_u8(p, i) as u32)) * 16777619
        }
    }
    return h
}

#inline never
fn sort(ptr<i32> a, i32 n) {
    for i32 i = 1; i < n; i += 1 {
        i32 v = get_i32(a, i)
        i32 j = i - 1
        for j >= 0 && get_i32(a, j) > v {
            put_i32(a, j + 1, get_i32(a, j))
            j -= 1
        }
        put_i32(a, j + 1, v)
    }
}

#inline never
fn advance(ptr<body_t> b, i32 n, f64 dt) {
    for i32 i = 0; i < n; i += 1 {
        for i32 j = i + 1; j < n; j += 1 {
            f64 dx = body(b, i).x - body(b, j).x
            f64 dy = body(b, i).y - body(b, j).y
            f64 dz = body(b, i).z - body(b, j).z
            f64 d2 = dx * dx + dy * dy + dz * dz + 0.01
            f64 mag = dt / (d2 * d2)
            body(b, i).vx -= dx * body(b, j).mass * mag
            body(b, i).vy -= dy * body(b, j).mass * mag
            body(b, i).vz -= dz * body(b, j).mass * mag
            body(b, j).vx += dx * body(b, i).mass * mag
            body(b, j).vy += dy * body(b, i).mass * mag
            body(b, j).vz += dz * body(b, i).mass * mag
        }
    }
    for i32 i = 0; i < n; i += 1 {
        body(b, i).x += dt * body(b, i).vx
        body(b, i).y += dt * body(b, i).vy
        body(b, i).z += dt * body(b, i).vz
    }
}

fn fill(ptr<i32> a, i32 n) {
    u32 s = 12345
    for i32 i = 0; i < n; i += 1 {
        s = s * 1103515245 + 12345
        put_i32(a, i, ((s >> 8) & 0xffff) as i32)
    }
}

#linkid getenv
fn c_getenv(anyptr s):anyptr

fn main() {
    i32 k = c_atoi(c_getenv('K'.to_cstr() as anyptr))
    ptr<i32> a = libc.malloc(4000000) as ptr<i32>
    fill(a, 4096)
    if k == 0 { println(fib(38)) }
    if k == 1 { println(digits(12000000)) }
    if k == 2 { println(maxsum(a, 4096, 60000)) }
    if k == 3 {
        i32 w = 7
        println(scale(a, &w, 4096, 60000, get_i32(a, 1)))
    }
    if k == 4 { println(common(a, 4096, 40000)) }
    if k == 5 {
        ptr<f64> m = libc.malloc(300 * 300 * 8 * 3) as ptr<f64>
        for i32 i = 0; i < 180000; i += 1 {
            put_f64(m, i, (i % 97) as f64)
        }
        matmul(m, (m as anyptr as i64 + 720000) as anyptr as ptr<f64>, (m as anyptr as i64 + 1440000) as anyptr as ptr<f64>, 300)
        matmul(m, (m as anyptr as i64 + 720000) as anyptr as ptr<f64>, (m as anyptr as i64 + 1440000) as anyptr as ptr<f64>, 300)
        println(get_f64(m, 180005))
    }
    if k == 6 {
        ptr<u8> f = libc.malloc(1000000) as ptr<u8>
        i32 t = 0
        for i32 i = 0; i < 60; i += 1 { t += sieve(f, 1000000) }
        println(t)
    }
    if k == 7 { println(collatz(1200000)) }
    if k == 8 { println(fnv(a as anyptr as ptr<u8>, 16384, 20000)) }
    if k == 9 {
        ptr<i32> q = libc.malloc(160000) as ptr<i32>
        fill(q, 40000)
        sort(q, 40000)
        println(get_i32(q, 20000))
    }
    if k == 10 {
        ptr<body_t> b = libc.malloc(64 * 56) as ptr<body_t>
        for i32 i = 0; i < 64; i += 1 {
            body(b, i).x = (i % 7) as f64
            body(b, i).y = (i % 11) as f64
            body(b, i).z = (i % 13) as f64
            body(b, i).vx = 0.0
            body(b, i).vy = 0.0
            body(b, i).vz = 0.0
            body(b, i).mass = (1 + i % 3) as f64
        }
        for i32 i = 0; i < 30000; i += 1 { advance(b, 64, 0.0001) }
        println(body(b, 3).x)
    }
}
