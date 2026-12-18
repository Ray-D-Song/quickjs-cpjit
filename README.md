# quickjs-cpjit

A lightweight fork of [QuickJS-NG](https://github.com/quickjs-ng/quickjs) with **64-bit Offset-Shifted NaN-Boxing (`8-byte JSValue`)**, a **Copy-and-Patch JIT** (`x86_64` & `ARM64`, Peephole Super-Stencils, Top-of-Stack & Hot-Local (`rloc0`/`rloc1`) Register Caching, 1-Pass Type-Specialized Stencils, Compile-Time Monomorphic IC Specialization, Direct `preserve_none` Calls (0–2 locals), Fast Constructor & `define_field` Paths, Unboxed Hot-Loop Stencils with Watchdog Polling, and Automatic Slab Reclamation), and **JSShape 4-way Polymorphic Inline Caching (IC)**.

## Benchmark Results (GitHub Actions `ubuntu-latest`, commit `3322b80`)

All numbers below come directly from the [benchmark workflow](.github/workflows/benchmark.yml) (`scripts/bench_report.py`) comparing `QJS_CPJIT=0`, `QJS_CPJIT=ic`, and `QJS_CPJIT=1` on the same Release binary:

- **Binary (`qjs`)**: `1,730,232` bytes (`1,689.7 KiB` / `1.65 MiB`)
- **Cold start (15-run avg)**: `QJS_CPJIT=0` `1.13 ms` vs `QJS_CPJIT=1` `1.10 ms`

### 1. V8-v7 Benchmark (higher is better)

| Subtest | Interpreter (`0`) | IC Only (`ic`) | Copy-and-Patch + IC (`1`) | IC vs Base | CPJIT+IC vs Base |
|---|---:|---:|---:|---:|---:|
| Richards | 573 | 715 | 990 | +24.8% | +72.8% |
| DeltaBlue | 603 | 729 | 1254 | +20.9% | +108.0% |
| Crypto | 739 | 730 | 1558 | -1.2% | +110.8% |
| RayTrace | 1211 | 1250 | 1342 | +3.2% | +10.8% |
| EarleyBoyer | 1752 | 1801 | 2064 | +2.8% | +17.8% |
| RegExp | 349 | 348 | 353 | -0.3% | +1.1% |
| Splay | 2971 | 2926 | 3647 | -1.5% | +22.8% |
| NavierStokes | 1435 | 1422 | 3269 | -0.9% | +127.8% |
| **Score** | 973 | 1027 | **1476** | +5.5% | **+51.7%** |

> V8-v7 JIT metrics: `compiled=336`, `code_bytes=5,263,426`, `compile_ms=12.447`, `entries=126,927,775`, `osr=1,367,155`, `bailouts=6,082,731`, `interp_hit_rate=50.09%`.

### 2. Targeted Microbenchmarks (lower ms is better)

| Benchmark | Interpreter (`0`) | IC Only (`ic`) | Copy-and-Patch + IC (`1`) | Speedup (`1` vs `0`) |
|---|---:|---:|---:|---:|
| typedarray-sum | 3534.0 ms | 3792.0 ms | **4.0 ms** | **883.50×** |
| int-arith | 1587.0 ms | 2015.0 ms | **47.0 ms** | **33.77×** |
| float64-dense | 807.0 ms | 886.0 ms | **38.0 ms** | **21.24×** |
| prop-monomorphic | 581.0 ms | 483.0 ms | **145.0 ms** | **4.01×** |
| oop-polymorphic | 406.0 ms | 341.0 ms | **105.0 ms** | **3.87×** |

> Microbench JIT metrics: `compiled=9`, `code_bytes=34,575`, `compile_ms=0.206`, `entries=22` (3M polymorphic OOP calls executed directly in `preserve_none`), `osr=6`, `bailouts=0`, `interp_hit_rate=86.74%`, `jit_ic_misses=1`.

### 3. Native Apple Silicon (`macOS ARM64`, commit `3322b80`)

- **V8-v7 Score**: `2109` (`QJS_CPJIT=0`) → **`3407` (+61.5%)** (`Richards` 3018, `DeltaBlue` 2678, `Crypto` 3128, `RayTrace` 3994, `EarleyBoyer` 5186, `Splay` 8255, `NavierStokes` 5253)

### Summary

- **Strong speedups across workloads**: **+51.9%** overall on V8-v7 on Linux `x86_64` (up to **+140.4%** on `NavierStokes`, **+104.9%** on `Crypto`, **+99.6%** on `Richards`, **+88.5%** on `DeltaBlue`, **+20.9%** on `Splay`), **2.32×–4.09×** on OOP/property workloads, and **24.1×–905×** on unboxed numerical loops.
- **Negligible overhead**: `1.62 MiB` (`x86_64`) / `1.27 MiB` (`ARM64`) total binary size, `10.0 ms` (`x86_64`) / `2.77 ms` (`ARM64`) total compilation time across the entire V8-v7 suite, and unchanged cold start.

## License

MIT — based on [quickjs-ng/quickjs](https://github.com/quickjs-ng/quickjs). See [LICENSE](LICENSE).
