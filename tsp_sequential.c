#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <float.h>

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
void nearest_neighbor(int *tour, City *cities, double **dist, int n) {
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
    int a = tour[i], b = tour[(i+1)%n];
    int c = tour[j], d = tour[(j+1)%n];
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
    if (!fp) { fprintf(stderr, "Cannot open %s\n", file); exit(1); }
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
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <city_file>\n", argv[0]);
        return 1;
    }

    /* Load */
    City *cities;
    int n = load_cities(argv[1], &cities);
    printf("Cities: %d\n", n);

    /* Build distance matrix */
    double **dist = build_dist(cities, n);

    /* Initialize tour */
    int *tour = malloc(n * sizeof(int));
    nearest_neighbor(tour, cities, dist, n);
    printf("Initial tour length: %.4f\n", tour_length(tour, n, dist));

    if (!validate(tour, n)) { fprintf(stderr, "Invalid initial tour!\n"); return 1; }

    /* 2-opt steepest descent */
    printf("Running 2-opt...\n");
    clock_t start = clock();

    int improved = 1, iters = 0;
    while (improved) {
        improved = 0;
        double best_delta = 0.0;
        int bi = -1, bj = -1;
        for (int i = 0; i < n-1; i++) {
            for (int j = i+2; j < n; j++) {
                if (i == 0 && j == n-1) continue;
                double d = delta(tour, n, dist, i, j);
                if (d < best_delta) { best_delta = d; bi = i; bj = j; }
            }
        }
        if (bi != -1) { apply_swap(tour, bi, bj); improved = 1; iters++; }
    }

    double elapsed = (double)(clock() - start) / CLOCKS_PER_SEC;
    double final_length = tour_length(tour, n, dist);

    if (!validate(tour, n)) { fprintf(stderr, "Invalid final tour!\n"); return 1; }

    /* Save tour for parallel validation */
    FILE *fp = fopen("tour_sequential.txt", "w");
    fprintf(fp, "# length: %.6f\n", final_length);
    for (int i = 0; i < n; i++) fprintf(fp, "%d\n", tour[i]);
    fclose(fp);

    printf("\n====== SEQUENTIAL 2-OPT RESULTS ======\n");
    printf("Cities            : %d\n",    n);
    printf("Iterations        : %d\n",    iters);
    printf("Final tour length : %.4f\n",  final_length);
    printf("Wall time (T1)    : %.4f s\n", elapsed);
    printf("Tour saved        : tour_sequential.txt\n");
    printf("=======================================\n");

    free(tour); free(cities);
    for (int i = 0; i < n; i++) free(dist[i]);
    free(dist);
    return 0;
}
