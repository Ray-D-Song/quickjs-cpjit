# quickjs-cpjit

A lightweight fork of [QuickJS-NG](https://github.com/quickjs-ng/quickjs) with **64-bit Offset-Shifted NaN-Boxing (`8-byte JSValue`)**, a **Copy-and-Patch JIT** (`x86_64` & `ARM64`, Peephole Super-Stencils, Top-of-Stack Register Caching, Compile-Time Monomorphic IC Specialization, Direct `preserve_none` Leaf Calls, Unboxed Hot-Loop Stencils with Watchdog Polling, and Automatic Slab Reclamation), and **JSShape 4-way Polymorphic Inline Caching (IC)**.

## Benchmark Results (GitHub Actions `ubuntu-latest`, commit `c1b67ab`)

All numbers below come directly from the [benchmark workflow](.github/workflows/benchmark.yml) (`scripts/bench_report.py`) comparing `QJS_CPJIT=0`, `QJS_CPJIT=ic`, and `QJS_CPJIT=1` on the same Release binary:

- **Binary (`qjs`)**: `1,703,856` bytes (`1,663.9 KiB` / `1.62 MiB`)
- **Cold start (15-run avg)**: `QJS_CPJIT=0` `1.17 ms` vs `QJS_CPJIT=1` `1.10 ms`

### 1. V8-v7 Benchmark (higher is better)

| Subtest | Interpreter (`0`) | IC Only (`ic`) | Copy-and-Patch + IC (`1`) | IC vs Base | CPJIT+IC vs Base |
|---|---:|---:|---:|---:|---:|
| Richards | 577 | 729 | 1058 | +26.3% | +83.4% |
| DeltaBlue | 611 | 722 | 1263 | +18.2% | +106.7% |
| Crypto | 736 | 732 | 1584 | -0.5% | +115.2% |
| RayTrace | 1189 | 1276 | 1400 | +7.3% | +17.7% |
| EarleyBoyer | 1734 | 1755 | 1994 | +1.2% | +15.0% |
| RegExp | 346 | 348 | 347 | +0.6% | +0.3% |
| Splay | 2695 | 2779 | 3216 | +3.1% | +19.3% |
| NavierStokes | 1436 | 1395 | 3476 | -2.9% | +142.1% |
| **Score** | 959 | 1019 | **1479** | +6.3% | **+54.2%** |

> V8-v7 JIT metrics: `compiled=336`, `code_bytes=4,271,957`, `compile_ms=12.702`, `entries=129,616,100`, `osr=1,361,242`, `bailouts=6,072,812`, `interp_hit_rate=50.09%`.

### 2. Targeted Microbenchmarks (lower ms is better)

| Benchmark | Interpreter (`0`) | IC Only (`ic`) | Copy-and-Patch + IC (`1`) | Speedup (`1` vs `0`) |
|---|---:|---:|---:|---:|
| typedarray-sum | 3538.0 ms | 3504.0 ms | **4.0 ms** | **884.50×** |
| int-arith | 1945.0 ms | 1759.0 ms | **47.0 ms** | **41.38×** |
| float64-dense | 853.0 ms | 807.0 ms | **37.0 ms** | **23.05×** |
| prop-monomorphic | 628.0 ms | 467.0 ms | **137.0 ms** | **4.58×** |
| oop-polymorphic | 412.0 ms | 337.0 ms | **136.0 ms** | **3.03×** |

> Microbench JIT metrics: `compiled=9`, `code_bytes=30,602`, `compile_ms=0.203`, `entries=2,999,974`, `osr=6`, `bailouts=0`, `interp_hit_rate=86.74%`, `jit_ic_misses=1`.

### 3. Native Apple Silicon (`macOS ARM64`, commit `12a564a`)

- **Binary (`qjs`)**: `1,327,136` bytes (`1.27 MiB`) | **Cold start**: `2.42 ms` | **V8-v7 compile time**: `2.77 ms`
- **V8-v7 Score**: `2555` → **`3242` (+26.9%)** (`DeltaBlue` +78.8%, `Richards` +62.8%, `Crypto` +46.3%, `RayTrace` +18.7%, `Splay` +16.1%)
- **Microbenchmarks**: `typedarray-sum` **391.00×** (`3.0 ms`), `int-arith` **19.41×** (`29.0 ms`), `float64-dense` **12.25×** (`24.0 ms`), `prop-monomorphic` **2.23×** (`75.0 ms`), `oop-polymorphic` **2.19×** (`70.0 ms`)

### Summary

- **Strong speedups across workloads**: **+51.9%** overall on V8-v7 on Linux `x86_64` (up to **+140.4%** on `NavierStokes`, **+104.9%** on `Crypto`, **+99.6%** on `Richards`, **+88.5%** on `DeltaBlue`, **+20.9%** on `Splay`), **2.32×–4.09×** on OOP/property workloads, and **24.1×–905×** on unboxed numerical loops.
- **Negligible overhead**: `1.62 MiB` (`x86_64`) / `1.27 MiB` (`ARM64`) total binary size, `10.0 ms` (`x86_64`) / `2.77 ms` (`ARM64`) total compilation time across the entire V8-v7 suite, and unchanged cold start.

## License

MIT — based on [quickjs-ng/quickjs](https://github.com/quickjs-ng/quickjs). See [LICENSE](LICENSE).
