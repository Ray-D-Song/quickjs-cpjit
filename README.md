# quickjs-cpjit

A lightweight fork of [QuickJS-NG](https://github.com/quickjs-ng/quickjs) with a **Copy-and-Patch JIT** (`x86_64` & `ARM64`, Peephole Super-Stencils, Top-of-Stack Register Caching, Compile-Time Monomorphic IC Specialization, Direct `preserve_none` Leaf Calls, Unboxed Hot-Loop Stencils with Watchdog Polling, and Automatic Slab Reclamation) and **JSShape 4-way Polymorphic Inline Caching (IC)**.

## Benchmark Results (GitHub Actions `ubuntu-latest`, commit `12a564a`)

All numbers below come directly from the [benchmark workflow](.github/workflows/benchmark.yml) (`scripts/bench_report.py`) comparing `QJS_CPJIT=0`, `QJS_CPJIT=ic`, and `QJS_CPJIT=1` on the same Release binary:

- **Binary (`qjs`)**: `1,703,720` bytes (`1,663.8 KiB` / `1.62 MiB`)
- **Cold start (15-run avg)**: `QJS_CPJIT=0` `1.10 ms` vs `QJS_CPJIT=1` `1.09 ms`

### 1. V8-v7 Benchmark (higher is better)

| Subtest | Interpreter (`0`) | IC Only (`ic`) | Copy-and-Patch + IC (`1`) | IC vs Base | CPJIT+IC vs Base |
|---|---:|---:|---:|---:|---:|
| Richards | 568 | 724 | 1134 | +27.5% | +99.6% |
| DeltaBlue | 608 | 745 | 1146 | +22.5% | +88.5% |
| Crypto | 711 | 629 | 1457 | -11.5% | +104.9% |
| RayTrace | 1239 | 1245 | 1402 | +0.5% | +13.2% |
| EarleyBoyer | 1765 | 1835 | 2038 | +4.0% | +15.5% |
| RegExp | 335 | 331 | 322 | -1.2% | -3.9% |
| Splay | 2920 | 3001 | 3529 | +2.8% | +20.9% |
| NavierStokes | 1522 | 1496 | 3659 | -1.7% | +140.4% |
| **Score** | 972 | 1018 | **1476** | +4.7% | **+51.9%** |

> V8-v7 JIT metrics: `compiled=336`, `code_bytes=4,059,601`, `compile_ms=10.026`, `entries=126,104,889`, `osr=1,390,833`, `bailouts=6,122,307`, `interp_hit_rate=50.09%`.

### 2. Targeted Microbenchmarks (lower ms is better)

| Benchmark | Interpreter (`0`) | IC Only (`ic`) | Copy-and-Patch + IC (`1`) | Speedup (`1` vs `0`) |
|---|---:|---:|---:|---:|
| typedarray-sum | 3621.0 ms | 3630.0 ms | **4.0 ms** | **905.25×** |
| int-arith | 2014.0 ms | 2064.0 ms | **46.0 ms** | **43.78×** |
| float64-dense | 915.0 ms | 907.0 ms | **38.0 ms** | **24.08×** |
| prop-monomorphic | 606.0 ms | 458.0 ms | **148.0 ms** | **4.09×** |
| oop-polymorphic | 415.0 ms | 325.0 ms | **179.0 ms** | **2.32×** |

> Microbench JIT metrics: `compiled=9`, `code_bytes=28,885`, `compile_ms=0.161`, `entries=2,999,974`, `osr=6`, `bailouts=0`, `interp_hit_rate=86.74%`, `jit_ic_misses=1`.

### 3. Native Apple Silicon (`macOS ARM64`, commit `12a564a`)

- **Binary (`qjs`)**: `1,327,136` bytes (`1.27 MiB`) | **Cold start**: `2.42 ms` | **V8-v7 compile time**: `2.77 ms`
- **V8-v7 Score**: `2555` → **`3242` (+26.9%)** (`DeltaBlue` +78.8%, `Richards` +62.8%, `Crypto` +46.3%, `RayTrace` +18.7%, `Splay` +16.1%)
- **Microbenchmarks**: `typedarray-sum` **391.00×** (`3.0 ms`), `int-arith` **19.41×** (`29.0 ms`), `float64-dense` **12.25×** (`24.0 ms`), `prop-monomorphic` **2.23×** (`75.0 ms`), `oop-polymorphic` **2.19×** (`70.0 ms`)

### Summary

- **Strong speedups across workloads**: **+51.9%** overall on V8-v7 on Linux `x86_64` (up to **+140.4%** on `NavierStokes`, **+104.9%** on `Crypto`, **+99.6%** on `Richards`, **+88.5%** on `DeltaBlue`, **+20.9%** on `Splay`), **2.32×–4.09×** on OOP/property workloads, and **24.1×–905×** on unboxed numerical loops.
- **Negligible overhead**: `1.62 MiB` (`x86_64`) / `1.27 MiB` (`ARM64`) total binary size, `10.0 ms` (`x86_64`) / `2.77 ms` (`ARM64`) total compilation time across the entire V8-v7 suite, and unchanged cold start.

## License

MIT — based on [quickjs-ng/quickjs](https://github.com/quickjs-ng/quickjs). See [LICENSE](LICENSE).
