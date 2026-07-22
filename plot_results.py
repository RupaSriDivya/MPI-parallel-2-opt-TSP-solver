import csv, matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

T1 = {532: 0.0419, 783: 0.1252, 1173: 0.4191}
procs = [1, 2, 4, 8]
sizes = [532, 783, 1173]
modes = ["block", "cyclic"]
colors = {"block": "#2196F3", "cyclic": "#FF5722"}

data = []
with open("benchmarks/results.csv") as f:
    for row in csv.DictReader(f):
        data.append({"n": int(row["n"]), "p": int(row["processes"]),
                     "mode": row["mode"], "time": float(row["time"]),
                     "comm_ratio": float(row["comm_ratio"])})

def get(n, mode, key):
    return [next(r[key] for r in data if r["n"]==n and r["p"]==p and r["mode"]==mode) for p in procs]

fig, axes = plt.subplots(3, 3, figsize=(16, 14))
fig.suptitle("MPI Parallel 2-opt TSP — Scaling Analysis", fontsize=16, fontweight="bold")

for ax, n in zip([axes[0,0], axes[0,1], axes[2,0]], sizes[:3]):
    for mode in modes:
        times = get(n, mode, "time")
        speedup = [T1[n]/t for t in times]
        ax.plot(procs, speedup, "o-", color=colors[mode], label=mode.capitalize(), linewidth=2)
    ax.plot(procs, procs, "k--", label="Ideal", linewidth=1.5)
    ax.set_title(f"Speedup — {n} Cities", fontweight="bold")
    ax.set_xlabel("MPI Processes"); ax.set_ylabel("Speedup (T1/Tp)")
    ax.legend(); ax.grid(True, alpha=0.3)

ax3 = axes[0,2]
for n, mode in [(532,"block"),(532,"cyclic"),(783,"block"),(783,"cyclic"),(1173,"block"),(1173,"cyclic")]:
    times = get(n, mode, "time")
    eff = [100*T1[n]/t/p for t,p in zip(times,procs)]
    ax3.plot(procs, eff, "o-", label=f"{n}/{mode.capitalize()}", linewidth=2)
ax3.axhline(100, color="k", linestyle="--", linewidth=1.5, label="Ideal")
ax3.set_title("Parallel Efficiency", fontweight="bold")
ax3.set_xlabel("MPI Processes"); ax3.set_ylabel("Efficiency (%)")
ax3.legend(fontsize=7); ax3.grid(True, alpha=0.3)

for ax, n in zip([axes[1,0], axes[1,1]], [532, 783]):
    x = [p-0.2 for p in procs]
    bvals = get(n, "block", "comm_ratio")
    cvals = get(n, "cyclic", "comm_ratio")
    ax.bar([p-0.2 for p in procs], bvals, 0.35, color=colors["block"], label="Block")
    ax.bar([p+0.2 for p in procs], cvals, 0.35, color=colors["cyclic"], label="Cyclic")
    ax.set_title(f"Comm Overhead % — {n} Cities", fontweight="bold")
    ax.set_xlabel("MPI Processes"); ax.set_ylabel("Comm / Total Time (%)")
    ax.set_xticks(procs); ax.legend(); ax.grid(True, alpha=0.3)

ax6 = axes[1,2]
for n, mode in [(532,"block"),(532,"cyclic"),(783,"block"),(783,"cyclic")]:
    times = get(n, mode, "time")
    ls = "-" if mode=="cyclic" else "--"
    ax6.plot(procs, times, f"o{ls}", color=colors[mode], label=f"{n}/{mode.capitalize()}", linewidth=2)
ax6.set_title("Execution Time vs Processes", fontweight="bold")
ax6.set_xlabel("MPI Processes"); ax6.set_ylabel("Time (seconds)")
ax6.legend(fontsize=8); ax6.grid(True, alpha=0.3)

axes[2,1].axis("off"); axes[2,2].axis("off")

plt.tight_layout()
plt.savefig("benchmarks/scaling_results.png", dpi=150, bbox_inches="tight")
print("Plot saved: benchmarks/scaling_results.png")
