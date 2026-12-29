#!/usr/bin/env python3
"""Generate benchmark comparison charts directly from docs/benchmark.csv."""
import csv
import sys
from pathlib import Path

try:
    import matplotlib
    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
except ImportError:
    print("matplotlib not installed; skipping PNG chart generation.", file=sys.stderr)
    sys.exit(1)

csv_path = Path("docs/benchmark.csv")
if not csv_path.exists():
    print(f"Missing {csv_path}", file=sys.stderr)
    sys.exit(1)

data = {}
capacities = []
with csv_path.open() as f:
    reader = csv.DictReader(f)
    for row in reader:
        name = row["structure"]
        cap = int(row["capacity"])
        if cap not in capacities:
            capacities.append(cap)
        data.setdefault(name, {})[cap] = (
            float(row["median_push_ms"]),
            float(row["median_cycle_ms"]),
            int(row["calculated_memory_bytes"]),
        )

capacities.sort()
structures = list(data.keys())
x = range(len(capacities))
width = 0.25

fig, axes = plt.subplots(1, 3, figsize=(15, 4.8))
colors = ["#2b7bba", "#d97706", "#c0392b"]

# 1. Push workload (20,000 pushes)
ax = axes[0]
for i, s in enumerate(structures):
    vals = [data[s][c][0] for c in capacities]
    ax.bar([pos + (i - 1) * width for pos in x], vals, width, label=s, color=colors[i % len(colors)])
ax.set_title("20,000 Pushes (Median ms)")
ax.set_xlabel("Capacity")
ax.set_ylabel("Time (ms)")
ax.set_xticks(list(x))
ax.set_xticklabels([str(c) for c in capacities])
ax.set_yscale("log")
ax.grid(axis="y", linestyle="--", alpha=0.5)
ax.legend(fontsize=8)

# 2. Undo/Redo Cycles
ax = axes[1]
for i, s in enumerate(structures):
    vals = [data[s][c][1] for c in capacities]
    ax.bar([pos + (i - 1) * width for pos in x], vals, width, label=s, color=colors[i % len(colors)])
ax.set_title("Undo/Redo Cycles (Median ms)")
ax.set_xlabel("Capacity")
ax.set_ylabel("Time (ms)")
ax.set_xticks(list(x))
ax.set_xticklabels([str(c) for c in capacities])
ax.grid(axis="y", linestyle="--", alpha=0.5)
ax.legend(fontsize=8)

# 3. Calculated Memory
ax = axes[2]
for i, s in enumerate(structures):
    vals = [data[s][c][2] / 1024.0 for c in capacities]
    ax.bar([pos + (i - 1) * width for pos in x], vals, width, label=s, color=colors[i % len(colors)])
ax.set_title("Calculated Memory (KiB)")
ax.set_xlabel("Capacity")
ax.set_ylabel("Memory (KiB, calculated)")
ax.set_xticks(list(x))
ax.set_xticklabels([str(c) for c in capacities])
ax.grid(axis="y", linestyle="--", alpha=0.5)
ax.legend(fontsize=8)

fig.suptitle("Machine Configuration Management — History Storage Comparison (Calculated Memory & Measured Median Runtime)", fontsize=11)
plt.tight_layout()
out_path = Path("docs/benchmark_graph.png")
plt.savefig(out_path, dpi=150)
print(f"Saved {out_path}")
