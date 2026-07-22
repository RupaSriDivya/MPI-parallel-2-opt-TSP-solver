import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

processes  = [1,      2,      4     ]
cities     = [532,    783,    1173  ]
times      = [0.0426, 0.0638, 0.1079]
comm_ratio = [0.0,    0.9,    2.6   ]

ideal = [times[0]] * len(processes)

fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(12, 5))
fig.suptitle("Weak Scaling Analysis — MPI Parallel 2-opt TSP", fontsize=14, fontweight="bold")

ax1.plot(processes, times, "o-", color="#FF5722", linewidth=2.5, markersize=9, label="Actual")
ax1.plot(processes, ideal, "k--", linewidth=1.5, label="Ideal (constant)")
ax1.set_title("Execution Time vs Processes\n(TSPLIB instances)", fontweight="bold")
ax1.set_xlabel("MPI Processes")
ax1.set_ylabel("Time (seconds)")
ax1.set_xticks(processes)
ax1.set_xticklabels([f"p={p}\nn={n}" for p,n in zip(processes,cities)])
ax1.legend()
ax1.grid(True, alpha=0.3)
for p, t in zip(processes, times):
    ax1.annotate(f"{t:.4f}s", (p, t), textcoords="offset points", xytext=(0,12), ha="center", fontsize=10)

efficiency = [100.0 * times[0] / t for t in times]
ax2.plot(processes, efficiency, "o-", color="#2196F3", linewidth=2.5, markersize=9, label="Efficiency")
ax2.axhline(100, color="k", linestyle="--", linewidth=1.5, label="Ideal (100%)")
ax2.set_title("Weak Scaling Efficiency\n(TSPLIB instances)", fontweight="bold")
ax2.set_xlabel("MPI Processes")
ax2.set_ylabel("Weak Scaling Efficiency (%)")
ax2.set_xticks(processes)
ax2.set_xticklabels([f"p={p}\nn={n}" for p,n in zip(processes,cities)])
ax2.legend()
ax2.grid(True, alpha=0.3)
for p, e in zip(processes, efficiency):
    ax2.annotate(f"{e:.1f}%", (p, e), textcoords="offset points", xytext=(0,12), ha="center", fontsize=10)

plt.tight_layout()
plt.savefig("benchmarks/weak_scaling.png", dpi=150, bbox_inches="tight")
print("Plot saved: benchmarks/weak_scaling.png")
