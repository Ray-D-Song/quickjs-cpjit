# quickjs-cpjit

A lightweight fork of [QuickJS-NG](https://github.com/quickjs-ng/quickjs) with a **Copy-and-Patch JIT** and **JSShape 4-way Polymorphic Inline Caching (IC)**.

## Benchmark Results (GitHub Actions `ubuntu-latest`, commit `11cbf06`)

All numbers below come directly from the [benchmark workflow](.github/workflows/benchmark.yml) (`scripts/bench_report.py`) comparing `QJS_CPJIT=0`, `QJS_CPJIT=ic`, and `QJS_CPJIT=1` on the same Release binary:

- **Binary (`qjs`)**: `1,594,488` bytes (`1,557.1 KiB` / `1.52 MiB`)
- **Cold start (15-run avg)**: `QJS_CPJIT=0` `0.92 ms` vs `QJS_CPJIT=1` `0.93 ms`

### 1. V8-v7 Benchmark (higher is better)

| Subtest | Interpreter (`0`) | IC Only (`ic`) | Copy-and-Patch + IC (`1`) | IC vs Base | CPJIT+IC vs Base |
|---|---:|---:|---:|---:|---:|
| Richards | 786 | 934 | 1033 | +18.8% | +31.4% |
| DeltaBlue | 784 | 986 | 914 | +25.8% | +16.6% |
| Crypto | 848 | 875 | 1192 | +3.2% | +40.6% |
| RayTrace | 1722 | 1769 | 1861 | +2.7% | +8.1% |
| EarleyBoyer | 2244 | 2286 | 2377 | +1.9% | +5.9% |
| RegExp | 456 | 453 | 456 | -0.7% | +0.0% |
| Splay | 3598 | 3655 | 3782 | +1.6% | +5.1% |
| NavierStokes | 1725 | 1723 | 2962 | -0.1% | +71.7% |
| **Score** | 1244 | 1321 | **1499** | +6.2% | **+20.5%** |

> V8-v7 JIT metrics: `compiled=336`, `code_bytes=2,967,425`, `compile_ms=7.853`, `entries=128,966,027`, `osr=2,372,913`, `bailouts=15,610,933`.

### 2. Targeted Microbenchmarks (lower ms is better)

| Benchmark | Interpreter (`0`) | IC Only (`ic`) | Copy-and-Patch + IC (`1`) | Speedup (`1` vs `0`) |
|---|---:|---:|---:|---:|
| typedarray-sum | 3130.0 ms | 3162.0 ms | **1496.0 ms** | **2.09×** |
| int-arith | 1460.0 ms | 1487.0 ms | **1156.0 ms** | **1.26×** |
| float64-dense | 685.0 ms | 683.0 ms | **486.0 ms** | **1.41×** |
| prop-monomorphic | 479.0 ms | 383.0 ms | **235.0 ms** | **2.04×** |
| oop-polymorphic | 314.0 ms | 272.0 ms | **304.0 ms** | **1.03×** |

> Microbench JIT metrics: `compiled=9`, `code_bytes=26,151`, `compile_ms=0.184`, `entries=2,999,974`, `osr=6`, `bailouts=0`.

### Summary

- **Zero regressions across all 8 V8-v7 subtests and all 5 microbenchmarks**, delivering **+20.5%** overall on V8-v7 (up to **+71.7%** on `NavierStokes`, **+40.6%** on `Crypto`, **+31.4%** on `Richards`) and **2.04×–2.09×** on property-access and `TypedArray` loops.
- **Negligible overhead**: `1.52 MiB` total binary size, `7.85 ms` total compilation time across the entire V8-v7 suite, and unchanged `< 1 ms` cold start.

## License

MIT — based on [quickjs-ng/quickjs](https://github.com/quickjs-ng/quickjs). See [LICENSE](LICENSE).
