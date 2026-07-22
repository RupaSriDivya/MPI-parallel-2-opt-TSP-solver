CC      = gcc
MPICC   = mpicc
CFLAGS  = -O2 -Wall
LDFLAGS = -lm

.PHONY: all clean run-seq run-par

all: tsp_seq tsp_par

tsp_seq: src/tsp_sequential.c
	$(CC) $(CFLAGS) -o $@ $< $(LDFLAGS)

tsp_par: src/tsp_parallel.c
	$(MPICC) $(CFLAGS) -o $@ $< $(LDFLAGS)

# Example: make run-seq FILE=data/cities_532.txt
run-seq: tsp_seq
	./tsp_seq $(FILE)

# Example: make run-par FILE=data/cities_532.txt NP=4 MODE=cyclic
run-par: tsp_par
	mpirun --mca btl ^openib -np $(NP) ./tsp_par $(FILE) $(MODE)

clean:
	rm -f tsp_seq tsp_par tour_sequential.txt tour_parallel.txt
