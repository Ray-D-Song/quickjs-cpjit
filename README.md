# quickjs-cpjit

A lightweight fork of [QuickJS-NG](https://github.com/quickjs-ng/quickjs) with **64-bit Offset-Shifted NaN-Boxing (`8-byte JSValue`)**, a **Copy-and-Patch JIT** (`x86_64` & `ARM64`, Peephole Super-Stencils, Top-of-Stack & Hot-Local (`rloc0`/`rloc1`) Register Caching, 1-Pass Type-Specialized Stencils, Compile-Time Monomorphic IC Specialization, Direct `preserve_none` Calls (0–2 locals), Fast Constructor & `define_field` Paths, Unboxed Hot-Loop Stencils with Watchdog Polling, and Automatic Slab Reclamation), a **Lightweight Native RegExp JIT (`x86_64` & `ARM64`, Prefix/Bitmap Accelerator + Native Backtracking)**, and **JSShape 4-way Polymorphic Inline Caching (IC)**.

## Benchmark Results (GitHub Actions `ubuntu-latest`, commit `265c062`)

All numbers below come directly from the [benchmark workflow](.github/workflows/benchmark.yml) (`scripts/bench_report.py`) comparing `QJS_CPJIT=0`, `QJS_CPJIT=ic`, and `QJS_CPJIT=1` on the same Release binary:

- **Binary (`qjs`)**: `1,751,152` bytes (`1,710.1 KiB` / `1.67 MiB`)
- **Cold start (15-run avg)**: `QJS_CPJIT=0` `1.13 ms` vs `QJS_CPJIT=1` `1.10 ms`

### 1. V8-v7 Benchmark (higher is better)

| Subtest | Interpreter (`0`) | IC Only (`ic`) | Copy-and-Patch + IC (`1`) | IC vs Base | CPJIT+IC vs Base |
|---|---:|---:|---:|---:|---:|
| Richards | 575 | 715 | 989 | +24.3% | +72.0% |
| DeltaBlue | 608 | 735 | 1266 | +20.9% | +108.2% |
| Crypto | 732 | 710 | 1552 | -3.0% | +112.0% |
| RayTrace | 1196 | 1263 | 1319 | +5.6% | +10.3% |
| EarleyBoyer | 1746 | 1806 | 2031 | +3.4% | +16.3% |
| RegExp | 338 | 334 | **411** | -1.2% | **+21.6%** |
| Splay | 3050 | 3001 | 3781 | -1.6% | +24.0% |
| NavierStokes | 1378 | 1379 | 3258 | +0.1% | +136.4% |
| **Score** | 966 | 1020 | **1505** | +5.6% | **+55.8%** |

> V8-v7 JIT metrics: `compiled=336`, `code_bytes=5,263,426`, `compile_ms=12.101`, `entries=126,888,859`, `osr=1,349,407`, `bailouts=5,853,242`, `interp_hit_rate=50.09%`.

### 2. Targeted Microbenchmarks (lower ms is better)

| Benchmark | Interpreter (`0`) | IC Only (`ic`) | Copy-and-Patch + IC (`1`) | Speedup (`1` vs `0`) |
|---|---:|---:|---:|---:|
| typedarray-sum | 3529.0 ms | 3537.0 ms | **4.0 ms** | **882.25×** |
| int-arith | 1804.0 ms | 1777.0 ms | **46.0 ms** | **39.22×** |
| float64-dense | 805.0 ms | 816.0 ms | **38.0 ms** | **21.18×** |
| prop-monomorphic | 585.0 ms | 478.0 ms | **145.0 ms** | **4.03×** |
| oop-polymorphic | 407.0 ms | 333.0 ms | **109.0 ms** | **3.73×** |

> Microbench JIT metrics: `compiled=9`, `code_bytes=34,575`, `compile_ms=0.155`, `entries=22` (3M polymorphic OOP calls executed directly in `preserve_none`), `osr=6`, `bailouts=0`, `interp_hit_rate=86.74%`, `jit_ic_misses=1`.

### 3. Native Apple Silicon (`macOS ARM64`, commit `265c062`)

- **V8-v7 Score**: `2109` (`QJS_CPJIT=0`) → **`3550` (+68.3%)** (`Richards` 3029, `DeltaBlue` 2735, `Crypto` 3186, `RayTrace` 4197, `EarleyBoyer` 5383, `RegExp` 1021 (+56.4%), `Splay` 8459, `NavierStokes` 5212)

### Summary

- **Strong speedups across all 8 V8-v7 workloads**: **+55.8%** overall on Linux `x86_64` and **+68.3%** on Apple Silicon `ARM64` (`NavierStokes` +136.4%, `Crypto` +112.0%, `DeltaBlue` +108.2%, `Richards` +72.0%, `Splay` +24.0%, `RegExp` +21.6% x86_64 / +56.4% ARM64), **3.73×–4.03×** on OOP/property workloads, and **21.2×–882×** on unboxed numerical loops.
- **Tiny footprint**: `1.67 MiB` total binary size, `12.1 ms` total compilation time across the entire V8-v7 suite, and unchanged cold start.

## License

MIT — based on [quickjs-ng/quickjs](https://github.com/quickjs-ng/quickjs). See [LICENSE](LICENSE).
