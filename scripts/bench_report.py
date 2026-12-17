#!/usr/bin/env python3
"""
Run QJS_CPJIT=0 (baseline) vs QJS_CPJIT=ic (IC-only) vs QJS_CPJIT=1 (Copy-and-Patch + IC)
and emit a Markdown comparison report (stdout + optional --output file).
"""
import argparse
import os
import re
import subprocess
import time

V8_ORDER = [
    "Richards",
    "DeltaBlue",
    "Crypto",
    "RayTrace",
    "EarleyBoyer",
    "RegExp",
    "Splay",
    "NavierStokes",
    "Score",
]

MICRO_ORDER = [
    "typedarray-sum",
    "int-arith",
    "float64-dense",
    "prop-monomorphic",
    "oop-polymorphic",
]


def run_cmd(cmd, cwd=None, env_extra=None):
    env = os.environ.copy()
    if env_extra:
        env.update(env_extra)
    p = subprocess.run(cmd, cwd=cwd, env=env, capture_output=True, text=True, check=True)
    return p.stdout, p.stderr


def run_v8(qjs_bin, v8_dir, mode, metrics=False):
    env = {"QJS_CPJIT": mode}
    if metrics:
        env["QJS_CPJIT_METRICS"] = "1"
    out, err = run_cmd([qjs_bin, "index.js"], cwd=v8_dir, env_extra=env)
    scores = {}
    for line in out.splitlines():
        m = re.match(r"^Score \(version \d+\):\s*(\d+)", line)
        if m:
            scores["Score"] = int(m.group(1))
            continue
        m = re.match(r"^([A-Za-z]+):\s*(\d+)$", line.strip())
        if m:
            scores[m.group(1)] = int(m.group(2))
    metrics_line = ""
    for line in err.splitlines():
        if "[qjs-cpjit]" in line:
            metrics_line = line.strip()
    return scores, metrics_line


def run_micro(qjs_bin, micro_js, mode, metrics=False):
    env = {"QJS_CPJIT": mode}
    if metrics:
        env["QJS_CPJIT_METRICS"] = "1"
    out, err = run_cmd([qjs_bin, micro_js], env_extra=env)
    results = {}
    for line in out.splitlines():
        m = re.match(r"^([a-zA-Z0-9_-]+):\s*([0-9.]+)\s*ms", line.strip())
        if m:
            results[m.group(1)] = float(m.group(2))
    metrics_line = ""
    for line in err.splitlines():
        if "[qjs-cpjit]" in line:
            metrics_line = line.strip()
    return results, metrics_line


def run_cold_start(qjs_bin, mode, runs=15):
    env = os.environ.copy()
    env["QJS_CPJIT"] = mode
    subprocess.run([qjs_bin, "-e", ""], env=env, stdout=subprocess.DEVNULL, check=True)
    t0 = time.perf_counter()
    for _ in range(runs):
        subprocess.run([qjs_bin, "-e", ""], env=env, stdout=subprocess.DEVNULL, check=True)
    return (time.perf_counter() - t0) * 1000.0 / runs


def fmt_pct(new_val, base_val):
    if not base_val:
        return "—"
    pct = (new_val - base_val) * 100.0 / base_val
    sign = "+" if pct >= 0 else ""
    return f"{sign}{pct:.1f}%"


def fmt_speedup(base_ms, new_ms):
    if not new_ms:
        return "—"
    return f"{base_ms / new_ms:.2f}×"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--qjs", required=True, help="Path to qjs binary")
    ap.add_argument("--output", default="", help="Optional path to write Markdown report")
    args = ap.parse_args()

    qjs_bin = os.path.abspath(args.qjs)
    repo_root = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
    v8_dir = os.path.join(repo_root, "benchmarks", "v8-v7")
    micro_js = os.path.join(repo_root, "benchmarks", "microbench_cpjit.js")

    bin_size = os.path.getsize(qjs_bin)
    commit = subprocess.check_output(["git", "rev-parse", "--short", "HEAD"], cwd=repo_root, text=True).strip()

    v8_off, _ = run_v8(qjs_bin, v8_dir, "0")
    v8_ic, _ = run_v8(qjs_bin, v8_dir, "ic")
    v8_on, v8_metrics = run_v8(qjs_bin, v8_dir, "1", metrics=True)

    micro_off, _ = run_micro(qjs_bin, micro_js, "0")
    micro_ic, _ = run_micro(qjs_bin, micro_js, "ic")
    micro_on, micro_metrics = run_micro(qjs_bin, micro_js, "1", metrics=True)

    cs_off = run_cold_start(qjs_bin, "0")
    cs_on = run_cold_start(qjs_bin, "1")

    lines = [
        f"# quickjs-cpjit Performance Report (`{commit}`)",
        "",
        f"- **Binary (`qjs`)**: `{bin_size:,}` bytes (`{bin_size / 1024:.1f} KiB` / `{bin_size / 1048576:.2f} MiB`)",
        f"- **Cold start (15-run avg)**: `QJS_CPJIT=0` `{cs_off:.2f} ms` vs `QJS_CPJIT=1` `{cs_on:.2f} ms`",
        "",
        "## 1. V8-v7 Benchmark (higher is better)",
        "",
        "| Subtest | Interpreter (`0`) | IC Only (`ic`) | Copy-and-Patch + IC (`1`) | IC vs Base | CPJIT+IC vs Base |",
        "|---|---:|---:|---:|---:|---:|",
    ]

    for k in V8_ORDER:
        b = v8_off.get(k, 0)
        ic = v8_ic.get(k, 0)
        on = v8_on.get(k, 0)
        label = f"**{k}**" if k == "Score" else k
        on_str = f"**{on}**" if k == "Score" else str(on)
        delta_on = f"**{fmt_pct(on, b)}**" if k == "Score" else fmt_pct(on, b)
        lines.append(f"| {label} | {b} | {ic} | {on_str} | {fmt_pct(ic, b)} | {delta_on} |")

    if v8_metrics:
        lines.extend(["", f"> V8-v7 JIT metrics: `{v8_metrics}`"])

    lines.extend([
        "",
        "## 2. Targeted Microbenchmarks (lower ms is better)",
        "",
        "| Benchmark | Interpreter (`0`) | IC Only (`ic`) | Copy-and-Patch + IC (`1`) | Speedup (`1` vs `0`) |",
        "|---|---:|---:|---:|---:|",
    ])

    for k in MICRO_ORDER:
        b = micro_off.get(k, 0.0)
        ic = micro_ic.get(k, 0.0)
        on = micro_on.get(k, 0.0)
        lines.append(f"| {k} | {b:.1f} ms | {ic:.1f} ms | **{on:.1f} ms** | **{fmt_speedup(b, on)}** |")

    if micro_metrics:
        lines.extend(["", f"> Microbench JIT metrics: `{micro_metrics}`"])

    report = "\n".join(lines) + "\n"
    print(report)
    if args.output:
        with open(args.output, "w") as f:
            f.write(report)


if __name__ == "__main__":
    main()
