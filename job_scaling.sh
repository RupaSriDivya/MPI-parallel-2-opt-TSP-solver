#!/bin/bash
#SBATCH --job-name=tsp_scaling
#SBATCH --output=results_hpc.txt
#SBATCH --ntasks=8
#SBATCH --cpus-per-task=1
#SBATCH --time=02:00:00

# Load modules
module load gcc11/11.3.0
module load openmpi/gcc/64/4.1.8

cd ~/tsp_parallel_2opt

echo "========================================"
echo "TSP PARALLEL 2-OPT — HPC EXPERIMENTS"
echo "========================================"
echo ""

# Sequential baselines
echo "--- SEQUENTIAL BASELINES ---"
./tsp_seq data/cities_500.txt
./tsp_seq data/cities_1000.txt
./tsp_seq data/cities_5000.txt

echo ""
echo "--- STRONG SCALING: n=500 ---"
for mode in block cyclic; do
    for p in 1 2 4 8; do
        echo "n=500 | p=$p | mode=$mode"
        mpirun -n $p ./tsp_par data/cities_500.txt $mode
    done
done

echo ""
echo "--- STRONG SCALING: n=1000 ---"
for mode in block cyclic; do
    for p in 1 2 4 8; do
        echo "n=1000 | p=$p | mode=$mode"
        mpirun -n $p ./tsp_par data/cities_1000.txt $mode
    done
done

echo ""
echo "--- STRONG SCALING: n=5000 ---"
for mode in block cyclic; do
    for p in 1 2 4 8; do
        echo "n=5000 | p=$p | mode=$mode"
        mpirun -n $p ./tsp_par data/cities_5000.txt $mode
    done
done

echo ""
echo "--- WEAK SCALING ---"
mpirun -n 1 ./tsp_par data/cities_500.txt cyclic
mpirun -n 2 ./tsp_par data/cities_1000.txt cyclic
mpirun -n 4 ./tsp_par data/cities_2000.txt cyclic

echo ""
echo "========================================"
echo "ALL EXPERIMENTS COMPLETE"
echo "========================================"
