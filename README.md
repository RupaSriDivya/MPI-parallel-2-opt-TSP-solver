# MPI-Based Parallelization of the 2-Opt Local Search Algorithm for the Traveling Salesman Problem

COSC 6360 — High Performance Computing, Spring 2026
Texas A&M University – Corpus Christi

## Project Overview

This project implements a distributed-memory parallel 2-opt local search
heuristic for the Traveling Salesman Problem (TSP) using MPI. It supports
two workload decomposition strategies — **Block** and **Cyclic** — and was
benchmarked on standard TSPLIB95 instances on the TAMUCC CREST HPC cluster.

## Project Structure

```
tsp_parallel_2opt/
├── src/
│   ├── tsp_parallel.c       # MPI parallel 2-opt implementation
│   └── tsp_sequential.c     # Sequential baseline implementation
├── data/
│   ├── att532.tsp           # Original TSPLIB att532 source file
│   ├── cities_532.txt       # TSPLIB att532 (532 cities, Padberg/Rinaldi)
│   ├── cities_783.txt       # TSPLIB rat783 (783 cities)
│   └── cities_1173.txt      # TSPLIB pcb1173 (1173 cities)
├── benchmarks/
│   ├── plot_results.py      # Generates strong-scaling plots
│   ├── plot_weak_scaling.py # Generates weak-scaling plot
│   ├── results.csv          # Raw benchmark results (strong scaling)
│   └── scaling_results.png  # Rendered strong-scaling figure
├── docs/
│   ├── parallel_programming_final_report.pdf  # Full written report
│   ├── output_screenshots_final.pdf            # Terminal/HPC output captures
│   └── ParallelComputing_FinalProject.key      # Presentation slides
├── job_scaling.sh           # SLURM job submission script
├── Makefile
└── README.md                # This file
```

## Dataset Information

Standard TSPLIB95 benchmark instances used:

| Instance | Cities (n) | Description |
|---|---|---|
| att532  | 532  | Padberg/Rinaldi |
| rat783  | 783  | — |
| pcb1173 | 1173 | — |

Source: [TSPLIB95 repository](https://comopt.ifi.uni-heidelberg.de/software/TSPLIB95/)
Format: `<id> <x> <y>` (one city per line, `#` lines are comments)

## Dependencies

- GCC 11.3.0 or later
- OpenMPI 4.1.8 or later
- Python 3 with matplotlib (for plots only)

On the TAMUCC CREST HPC cluster:

```bash
module load gcc11/11.3.0
module load openmpi/gcc/64/4.1.8
```

## Build

```bash
make
```

or manually:

```bash
mpicc -O2 -o tsp_par src/tsp_parallel.c -lm
gcc   -O2 -o tsp_seq src/tsp_sequential.c -lm
```

## Running the Sequential Baseline

```
Usage:   ./tsp_seq <city_file>
Example: ./tsp_seq data/cities_532.txt
```

Sample output:

```
Cities            : 532
Iterations        : 94
Final tour length : 90760.8686
Wall time (T1)    : 0.0419 s
```

## Running the Parallel Version

```
Usage:
  mpirun --mca btl ^openib -np <processes> ./tsp_par <city_file> <block|cyclic>

Examples:
  mpirun --mca btl ^openib -np 4 ./tsp_par data/cities_532.txt cyclic
  mpirun --mca btl ^openib -np 8 ./tsp_par data/cities_1173.txt block
```

Sample output (pcb1173, p=4, cyclic):

```
Cities            : 1173
Processes         : 4
Mode              : cyclic
Final tour length : 60306.0285
Total time (Tp)   : 0.1079 s
Comm/Total ratio  : 2.5%
```

> Note: `--mca btl ^openib` suppresses InfiniBand initialization warnings on the CREST cluster.

## Running on an HPC Cluster (SLURM)

```bash
module load gcc11/11.3.0
module load openmpi/gcc/64/4.1.8
mpicc -O2 -o tsp_par src/tsp_parallel.c -lm
gcc   -O2 -o tsp_seq src/tsp_sequential.c -lm
sbatch job_scaling.sh
squeue -u <your_username>
cat results_hpc.txt
```

## Generating Plots

```bash
python benchmarks/plot_results.py       # --> benchmarks/scaling_results.png
python benchmarks/plot_weak_scaling.py  # --> benchmarks/weak_scaling.png
```

## Correctness Validation

```bash
grep "Final tour length" tour_sequential.txt
grep "Final tour length" tour_parallel.txt
```

All parallel results match the sequential baseline exactly for all three
TSPLIB instances, across all process counts and decomposition modes.

## Results Summary

**Sequential baselines**

| Dataset | n | T1 (s) | Final tour |
|---|---|---|---|
| att532  | 532  | 0.0419 | 90,760.87 |
| rat783  | 783  | 0.1252 | 9,374.23  |
| pcb1173 | 1173 | 0.4191 | 60,306.03 |

**Best parallel results (cyclic decomposition)**

| Dataset | Processes | Speedup | Efficiency |
|---|---|---|---|
| att532  | p=4 | 3.64x | 91.1% |
| rat783  | p=8 | 4.42x | 55.3% |
| pcb1173 | p=8 | 6.03x | 75.3% |

See `docs/parallel_programming_final_report.pdf` for the full write-up,
including Amdahl's Law / Gustafson's Law analysis, load-imbalance
breakdown, and weak-scaling results, and `docs/output_screenshots_final.pdf`
for raw terminal captures from the HPC runs.

## Notes

- City files use the format `<id> <x> <y>` per line; `#` lines are comments.
- The program always starts from city index 0 for reproducibility.
- Tour output files (`tour_sequential.txt`, `tour_parallel.txt`) list city
  indices in visit order and are regenerated on each run (git-ignored).
