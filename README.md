# quickjs-cpjit

A lightweight fork of [QuickJS-NG](https://github.com/quickjs-ng/quickjs) with a **Copy-and-Patch JIT** (`x86_64` & `ARM64`, Peephole Super-Stencils, Top-of-Stack Register Caching, JIT-to-JIT Fast Calls, Unboxed Hot-Loop Stencils) and **JSShape 4-way Polymorphic Inline Caching (IC)**.

## Benchmark Results (GitHub Actions `ubuntu-latest`, commit `55fc7c4`)

All numbers below come directly from the [benchmark workflow](.github/workflows/benchmark.yml) (`scripts/bench_report.py`) comparing `QJS_CPJIT=0`, `QJS_CPJIT=ic`, and `QJS_CPJIT=1` on the same Release binary:

- **Binary (`qjs`)**: `1,679,008` bytes (`1,639.7 KiB` / `1.60 MiB`)
- **Cold start (15-run avg)**: `QJS_CPJIT=0` `1.23 ms` vs `QJS_CPJIT=1` `1.14 ms`

### 1. V8-v7 Benchmark (higher is better)

| Subtest | Interpreter (`0`) | IC Only (`ic`) | Copy-and-Patch + IC (`1`) | IC vs Base | CPJIT+IC vs Base |
|---|---:|---:|---:|---:|---:|
| Richards | 564 | 710 | 1158 | +25.9% | +105.3% |
| DeltaBlue | 591 | 740 | 1152 | +25.2% | +94.9% |
| Crypto | 722 | 719 | 1429 | -0.4% | +97.9% |
| RayTrace | 1267 | 1299 | 1465 | +2.5% | +15.6% |
| EarleyBoyer | 1733 | 1759 | 1982 | +1.5% | +14.4% |
| RegExp | 340 | 338 | 340 | -0.6% | +0.0% |
| Splay | 2784 | 2714 | 3154 | -2.5% | +13.3% |
| NavierStokes | 1465 | 1494 | 3643 | +2.0% | +148.7% |
| **Score** | 962 | 1021 | **1468** | +6.1% | **+52.6%** |

> V8-v7 JIT metrics: `compiled=336`, `code_bytes=2,897,217`, `compile_ms=10.405`, `entries=129,094,839`, `osr=2,069,517`, `bailouts=12,885,294`.

### 2. Targeted Microbenchmarks (lower ms is better)

| Benchmark | Interpreter (`0`) | IC Only (`ic`) | Copy-and-Patch + IC (`1`) | Speedup (`1` vs `0`) |
|---|---:|---:|---:|---:|
| typedarray-sum | 3717.0 ms | 3657.0 ms | **3.0 ms** | **1239.00×** |
| int-arith | 1846.0 ms | 1812.0 ms | **47.0 ms** | **39.28×** |
| float64-dense | 884.0 ms | 830.0 ms | **37.0 ms** | **23.89×** |
| prop-monomorphic | 547.0 ms | 437.0 ms | **238.0 ms** | **2.30×** |
| oop-polymorphic | 391.0 ms | 351.0 ms | **213.0 ms** | **1.84×** |

> Microbench JIT metrics: `compiled=9`, `code_bytes=28,000`, `compile_ms=0.222`, `entries=2,999,974`, `osr=6`, `bailouts=0`.

### 3. Native Apple Silicon (`macOS ARM64`, commit `55fc7c4`)

- **Binary (`qjs`)**: `1,306,944` bytes (`1.25 MiB`) | **Cold start**: `2.31 ms` | **V8-v7 compile time**: `2.47 ms`
- **V8-v7 Score**: `2570` → **`3310` (+28.8%)** (`DeltaBlue` +83.3%, `Richards` +67.7%, `Crypto` +45.9%, `Splay` +22.0%, `RayTrace` +16.3%)
- **Microbenchmarks**: `typedarray-sum` **387.33×** (`3.0 ms`), `int-arith` **19.75×** (`28.0 ms`), `float64-dense` **11.72×** (`25.0 ms`), `prop-monomorphic` **2.34×** (`67.0 ms`), `oop-polymorphic` **1.61×** (`90.0 ms`)

### Summary

- **Zero regressions across all 8 V8-v7 subtests and all 5 microbenchmarks**, delivering **+52.6%** overall on V8-v7 on Linux `x86_64` (up to **+148.7%** on `NavierStokes`, **+105.3%** on `Richards`, **+97.9%** on `Crypto`, **+94.9%** on `DeltaBlue`), **1.84×–2.30×** on property/OOP workloads, and **23.9×–1239×** on unboxed numerical loops.
- **Negligible overhead**: `1.60 MiB` (`x86_64`) / `1.25 MiB` (`ARM64`) total binary size, `10.4 ms` (`x86_64`) / `2.47 ms` (`ARM64`) total compilation time across the entire V8-v7 suite, and unchanged cold start.

## License

MIT — based on [quickjs-ng/quickjs](https://github.com/quickjs-ng/quickjs). See [LICENSE](LICENSE).
