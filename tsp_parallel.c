#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <float.h>
#include <mpi.h>

typedef struct { double x, y; } City;

/* ── Distance matrix ── */
double **build_dist(City *cities, int n) {
    double **d = malloc(n * sizeof(double *));
    for (int i = 0; i < n; i++) {
        d[i] = malloc(n * sizeof(double));
        for (int j = 0; j < n; j++) {
            double dx = cities[i].x - cities[j].x;
            double dy = cities[i].y - cities[j].y;
            d[i][j] = (i == j) ? 0.0 : sqrt(dx*dx + dy*dy);
        }
    }
    return d;
}

/* ── Tour length ── */
double tour_length(int *tour, int n, double **dist) {
    double total = 0.0;
    for (int i = 0; i < n; i++)
        total += dist[tour[i]][tour[(i+1)%n]];
    return total;
}

/* ── Validate tour ── */
int validate(int *tour, int n) {
    int *seen = calloc(n, sizeof(int));
    for (int i = 0; i < n; i++) {
        if (tour[i] < 0 || tour[i] >= n || seen[tour[i]]) {
            free(seen); return 0;
        }
        seen[tour[i]] = 1;
    }
    free(seen); return 1;
}

/* ── Nearest neighbor init ── */
void nearest_neighbor(int *tour, double **dist, int n) {
    int *visited = calloc(n, sizeof(int));
    tour[0] = 0; visited[0] = 1;
    for (int step = 1; step < n; step++) {
        int cur = tour[step-1], best = -1;
        double bdist = DBL_MAX;
        for (int j = 0; j < n; j++)
            if (!visited[j] && dist[cur][j] < bdist) {
                bdist = dist[cur][j]; best = j;
            }
        tour[step] = best; visited[best] = 1;
    }
    free(visited);
}

/* ── 2-opt delta ── */
static inline double delta(int *tour, int n, double **dist, int i, int j) {
    int a = tour[i],       b = tour[(i+1)%n];
    int c = tour[j],       d = tour[(j+1)%n];
    return (dist[a][c] + dist[b][d]) - (dist[a][b] + dist[c][d]);
}

/* ── Apply 2-opt swap ── */
void apply_swap(int *tour, int i, int j) {
    int l = i+1, r = j;
    while (l < r) {
        int tmp = tour[l]; tour[l] = tour[r]; tour[r] = tmp;
        l++; r--;
    }
}

/* ── Load cities ── */
int load_cities(const char *file, City **cities_out) {
    FILE *fp = fopen(file, "r");
    if (!fp) { fprintf(stderr, "Cannot open %s\n", file); MPI_Abort(MPI_COMM_WORLD, 1); }
    char line[256]; int n = 0;
    while (fgets(line, sizeof(line), fp))
        if (line[0] != '#' && line[0] != '\n') n++;
    rewind(fp);
    City *cities = malloc(n * sizeof(City));
    int idx = 0;
    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '#' || line[0] == '\n') continue;
        int id; double x, y;
        sscanf(line, "%d %lf %lf", &id, &x, &y);
        cities[idx].x = x; cities[idx].y = y; idx++;
    }
    fclose(fp);
    *cities_out = cities;
    return n;
}

int main(int argc, char *argv[]) {

    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (argc < 3) {
        if (rank == 0)
            fprintf(stderr, "Usage: %s <city_file> <block|cyclic>\n", argv[0]);
        MPI_Finalize(); return 1;
    }

    char *mode = argv[2];  /* "block" or "cyclic" */

    /* ── Step 1: Rank 0 loads cities, broadcasts to all ── */
    int n = 0;
    City *cities = NULL;

    if (rank == 0) {
        n = load_cities(argv[1], &cities);
        printf("Cities: %d | Processes: %d | Mode: %s\n", n, size, mode);
    }

    /* Broadcast number of cities */
    MPI_Bcast(&n, 1, MPI_INT, 0, MPI_COMM_WORLD);

    /* Allocate cities on non-root ranks */
    if (rank != 0) cities = malloc(n * sizeof(City));

    /* Broadcast city coordinates */
    MPI_Bcast(cities, n * 2, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    /* ── Step 2: All ranks build distance matrix ── */
    double **dist = build_dist(cities, n);

    /* ── Step 3: Rank 0 initializes tour, broadcasts to all ── */
    int *tour = malloc(n * sizeof(int));

    if (rank == 0) {
        nearest_neighbor(tour, dist, n);
        printf("Initial tour length: %.4f\n",
               tour_length(tour, n, dist));
    }

    MPI_Bcast(tour, n, MPI_INT, 0, MPI_COMM_WORLD);

    /* ── Step 4: Main parallel 2-opt loop ── */
    double t_compute = 0.0, t_comm = 0.0;
    double total_start = MPI_Wtime();

    int improved = 1, iters = 0;

    while (improved) {

        /* Each rank finds its local best swap */
        double local_best_delta = 0.0;
        int    local_best_i     = -1;
        int    local_best_j     = -1;

        /* ── BLOCK decomposition ── */
        if (strcmp(mode, "block") == 0) {
            int rows_per_rank = n / size;
            int start_i = rank * rows_per_rank;
            int end_i   = (rank == size-1) ? n-1 : start_i + rows_per_rank;

            double comp_start = MPI_Wtime();
            for (int i = start_i; i < end_i; i++) {
                for (int j = i+2; j < n; j++) {
                    if (i == 0 && j == n-1) continue;
                    double d = delta(tour, n, dist, i, j);
                    if (d < local_best_delta) {
                        local_best_delta = d;
                        local_best_i     = i;
                        local_best_j     = j;
                    }
                }
            }
            t_compute += MPI_Wtime() - comp_start;
        }

        /* ── CYCLIC decomposition ── */
        else {
            double comp_start = MPI_Wtime();
            for (int i = rank; i < n-1; i += size) {
                for (int j = i+2; j < n; j++) {
                    if (i == 0 && j == n-1) continue;
                    double d = delta(tour, n, dist, i, j);
                    if (d < local_best_delta) {
                        local_best_delta = d;
                        local_best_i     = i;
                        local_best_j     = j;
                    }
                }
            }
            t_compute += MPI_Wtime() - comp_start;
        }

        /*
         * ── Step 5: MPI_Allreduce with MPI_MINLOC ──
         * Find the globally best swap across all ranks.
         * MPI_MINLOC returns both the minimum value AND
         * the rank that holds it — exactly what we need.
         */
        struct { double val; int rank; } local_in, global_out;
        local_in.val  = local_best_delta;
        local_in.rank = rank;

        double comm_start = MPI_Wtime();
        MPI_Allreduce(&local_in, &global_out,
                      1, MPI_DOUBLE_INT,
                      MPI_MINLOC, MPI_COMM_WORLD);
        t_comm += MPI_Wtime() - comm_start;

        /* No improvement found anywhere — converged */
        if (global_out.val >= 0.0) { improved = 0; break; }

        /*
         * ── Step 6: Winning rank broadcasts its (i,j) swap ──
         * All ranks apply the same swap to stay consistent.
         */
        int swap[2];
        if (rank == global_out.rank) {
            swap[0] = local_best_i;
            swap[1] = local_best_j;
        }

        comm_start = MPI_Wtime();
        MPI_Bcast(swap, 2, MPI_INT, global_out.rank, MPI_COMM_WORLD);
        t_comm += MPI_Wtime() - comm_start;

        apply_swap(tour, swap[0], swap[1]);
        iters++;
    }

    double total_time = MPI_Wtime() - total_start;
    double final_length = tour_length(tour, n, dist);

    /* ── Step 7: Rank 0 reports results ── */
    if (rank == 0) {
        if (!validate(tour, n))
            fprintf(stderr, "WARNING: Final tour invalid!\n");

        printf("\n====== PARALLEL 2-OPT RESULTS ======\n");
        printf("Cities            : %d\n",    n);
        printf("Processes         : %d\n",    size);
        printf("Mode              : %s\n",    mode);
        printf("Iterations        : %d\n",    iters);
        printf("Final tour length : %.4f\n",  final_length);
        printf("Total time (Tp)   : %.4f s\n", total_time);
        printf("Compute time      : %.4f s\n", t_compute);
        printf("Comm overhead     : %.4f s\n", t_comm);
        printf("Comm/Total ratio  : %.1f%%\n",
               100.0 * t_comm / total_time);
        printf("=====================================\n");

        /* Save tour for validation against sequential */
        FILE *fp = fopen("tour_parallel.txt", "w");
        fprintf(fp, "# length: %.6f\n", final_length);
        for (int i = 0; i < n; i++) fprintf(fp, "%d\n", tour[i]);
        fclose(fp);
        printf("Tour saved: tour_parallel.txt\n");
    }

    free(tour); free(cities);
    for (int i = 0; i < n; i++) free(dist[i]);
    free(dist);

    MPI_Finalize();
    return 0;
}
