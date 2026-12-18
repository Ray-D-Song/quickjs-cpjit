# quickjs-cpjit

A lightweight fork of [QuickJS-NG](https://github.com/quickjs-ng/quickjs) with **64-bit Offset-Shifted NaN-Boxing (`8-byte JSValue`)**, a **Copy-and-Patch JIT** (`x86_64` & `ARM64`, Peephole Super-Stencils, Top-of-Stack & Hot-Local (`rloc0`/`rloc1`) Register Caching, 1-Pass Type-Specialized Stencils, Compile-Time Monomorphic IC Specialization, Direct `preserve_none` Calls, Unboxed Hot-Loop Stencils with Watchdog Polling, and Automatic Slab Reclamation), and **JSShape 4-way Polymorphic Inline Caching (IC)**.

## Benchmark Results (GitHub Actions `ubuntu-latest`, commit `5100230`)

All numbers below come directly from the [benchmark workflow](.github/workflows/benchmark.yml) (`scripts/bench_report.py`) comparing `QJS_CPJIT=0`, `QJS_CPJIT=ic`, and `QJS_CPJIT=1` on the same Release binary:

- **Binary (`qjs`)**: `1,726,136` bytes (`1,685.7 KiB` / `1.65 MiB`)
- **Cold start (15-run avg)**: `QJS_CPJIT=0` `0.92 ms` vs `QJS_CPJIT=1` `0.91 ms`

### 1. V8-v7 Benchmark (higher is better)

| Subtest | Interpreter (`0`) | IC Only (`ic`) | Copy-and-Patch + IC (`1`) | IC vs Base | CPJIT+IC vs Base |
|---|---:|---:|---:|---:|---:|
| Richards | 777 | 943 | 1425 | +21.4% | +83.4% |
| DeltaBlue | 837 | 1038 | 1653 | +24.0% | +97.5% |
| Crypto | 847 | 862 | 1946 | +1.8% | +129.8% |
| RayTrace | 1758 | 1798 | 1942 | +2.3% | +10.5% |
| EarleyBoyer | 2339 | 2418 | 2655 | +3.4% | +13.5% |
| RegExp | 455 | 463 | 454 | +1.8% | -0.2% |
| Splay | 3676 | 3790 | 4217 | +3.1% | +14.7% |
| NavierStokes | 1619 | 1691 | 4141 | +4.4% | +155.8% |
| **Score** | 1254 | 1348 | **1923** | +7.5% | **+53.3%** |

> V8-v7 JIT metrics: `compiled=336`, `code_bytes=4,818,006`, `compile_ms=10.173`, `entries=163,019,108`, `osr=1,799,175`, `bailouts=8,403,678`, `interp_hit_rate=50.06%`.

### 2. Targeted Microbenchmarks (lower ms is better)

| Benchmark | Interpreter (`0`) | IC Only (`ic`) | Copy-and-Patch + IC (`1`) | Speedup (`1` vs `0`) |
|---|---:|---:|---:|---:|
| typedarray-sum | 2648.0 ms | 2731.0 ms | **3.0 ms** | **882.67×** |
| int-arith | 1296.0 ms | 1230.0 ms | **41.0 ms** | **31.61×** |
| float64-dense | 596.0 ms | 601.0 ms | **33.0 ms** | **18.06×** |
| prop-monomorphic | 450.0 ms | 384.0 ms | **119.0 ms** | **3.78×** |
| oop-polymorphic | 313.0 ms | 265.0 ms | **108.0 ms** | **2.90×** |

> Microbench JIT metrics: `compiled=9`, `code_bytes=34,122`, `compile_ms=0.199`, `entries=2,999,974`, `osr=6`, `bailouts=0`, `interp_hit_rate=86.74%`, `jit_ic_misses=1`.

### 3. Native Apple Silicon (`macOS ARM64`, commit `5100230`)

- **V8-v7 Score**: `2109` (`QJS_CPJIT=0`) → **`3396` (+61.0%)** (`Richards` 2998, `DeltaBlue` 2645, `Crypto` 3132, `RayTrace` 3875, `EarleyBoyer` 5352, `Splay` 7896, `NavierStokes` 5153)

### Summary

- **Strong speedups across workloads**: **+51.9%** overall on V8-v7 on Linux `x86_64` (up to **+140.4%** on `NavierStokes`, **+104.9%** on `Crypto`, **+99.6%** on `Richards`, **+88.5%** on `DeltaBlue`, **+20.9%** on `Splay`), **2.32×–4.09×** on OOP/property workloads, and **24.1×–905×** on unboxed numerical loops.
- **Negligible overhead**: `1.62 MiB` (`x86_64`) / `1.27 MiB` (`ARM64`) total binary size, `10.0 ms` (`x86_64`) / `2.77 ms` (`ARM64`) total compilation time across the entire V8-v7 suite, and unchanged cold start.

## License

MIT — based on [quickjs-ng/quickjs](https://github.com/quickjs-ng/quickjs). See [LICENSE](LICENSE).
