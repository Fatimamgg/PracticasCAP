#define _GNU_SOURCE
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <omp.h>
#include <mpi.h>

#include "colormap.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

// Simulation parameters
static const unsigned int N = 500;

static const float SOURCE_TEMP = 5000.0f;
static const float BOUNDARY_TEMP = 1000.0f;

static const float MIN_DELTA = 0.05f;
static const unsigned int MAX_ITERATIONS = 20000;


static unsigned int idx(unsigned int x, unsigned int y, unsigned int stride) {
    return y * stride + x;
}


static void init(unsigned int source_x, unsigned int source_y, float * matrix) {
	// init
	memset(matrix, 0, N * N * sizeof(float));

	// place source
	matrix[idx(source_x, source_y, N)] = SOURCE_TEMP;

	// fill borders
	for (unsigned int x = 0; x < N; ++x) {
		matrix[idx(x, 0,   N)] = BOUNDARY_TEMP;
		matrix[idx(x, N-1, N)] = BOUNDARY_TEMP;
	}
	for (unsigned int y = 0; y < N; ++y) {
		matrix[idx(0,   y, N)] = BOUNDARY_TEMP;
		matrix[idx(N-1, y, N)] = BOUNDARY_TEMP;
	}
}


static void step(unsigned int source_x, unsigned int source_y, unsigned int inicio_fila, unsigned int filas_local, const float * current, float * next) {

	for (unsigned int ly = 1; ly <= filas_local; ++ly) {
		unsigned int gy = inicio_fila + (ly - 1);
		if (gy == 0 || gy == N-1) continue;
			for (unsigned int x = 1; x < N-1; ++x) {
				if ((gy == source_y) && (x == source_x)) {
					continue;
				}
				next[idx(x, ly, N)] = (current[idx(x, ly-1, N)] +
									  current[idx(x-1, ly, N)] +
									  current[idx(x+1, ly, N)] +
									  current[idx(x, ly+1, N)]) / 4.0f;
			}
		}
	
}



static float diff(unsigned int inicio_fila, unsigned int filas_local, const float * current, const float * next) {
	float maxdiff = 0.0f;
	for (unsigned int ly = 1; ly <= filas_local; ++ly) {
		unsigned int gy = inicio_fila + (ly - 1);
		if (gy == 0 || gy == N-1) continue;
		for (unsigned int x = 1; x < N-1; ++x) {
			maxdiff = fmaxf(maxdiff, fabsf(next[idx(x, ly, N)] - current[idx(x, ly, N)]));
		}
	}
	return maxdiff;
}


void write_png(float * current, int iter) {
	char file[100];
	uint8_t * image = malloc(3 * N * N * sizeof(uint8_t));
	float maxval = fmaxf(SOURCE_TEMP, BOUNDARY_TEMP);

	for (unsigned int y = 0; y < N; ++y) {
		for (unsigned int x = 0; x < N; ++x) {
			unsigned int i = idx(x, y, N);
			colormap_rgb(COLORMAP_MAGMA, current[i], 0.0f, maxval, &image[3*i], &image[3*i + 1], &image[3*i + 2]);
		}
	}
	sprintf(file,"heat%i.png", iter);
	stbi_write_png(file, N, N, 3, image, 3 * N);

	free(image);
}


int main() {
	int rank, size;
	MPI_Status status;
	MPI_Init(NULL, NULL);
	MPI_Comm_rank(MPI_COMM_WORLD, &rank);
	MPI_Comm_size(MPI_COMM_WORLD, &size);

	srand(0);
	unsigned int source_x = rand() % (N-2) + 1;
	unsigned int source_y = rand() % (N-2) + 1;

	unsigned int filas_local = N / size;
	unsigned int inicio_fila = rank * filas_local;
	int chunk = filas_local * N;
	
	float * matriz_global = NULL;
	if (rank == 0) {
		printf("Heat source at (%u, %u)\n", source_x, source_y);
		matriz_global = malloc(N * N * sizeof(float));
		init(source_x, source_y, matriz_global);
	}
	size_t local_size = (filas_local + 2 ) * N * sizeof(float);
	float * current = calloc((filas_local + 2) * N, sizeof(float));
	float * next = calloc((filas_local + 2) * N, sizeof(float));
	
	MPI_Scatter(matriz_global, chunk, MPI_FLOAT, &current[idx(0, 1, N)], chunk, MPI_FLOAT, 0, MPI_COMM_WORLD);
	memcpy(next, current, local_size);

	double start = MPI_Wtime();

	float t_diff = SOURCE_TEMP;
	for (unsigned int it = 0; (it < MAX_ITERATIONS) && (t_diff > MIN_DELTA); ++it) {
		if (rank % 2 == 0) {
			if (rank < size - 1) {
				MPI_Send(&current[idx(0, filas_local, N)], N, MPI_FLOAT, rank + 1, 0, MPI_COMM_WORLD);
				MPI_Recv(&current[idx(0, filas_local + 1, N)], N, MPI_FLOAT, rank + 1, 1, MPI_COMM_WORLD, &status);
			}
			if (rank > 0) {
				MPI_Send(&current[idx(0, 1, N)], N, MPI_FLOAT, rank - 1, 1, MPI_COMM_WORLD);
				MPI_Recv(&current[idx(0, 0, N)], N, MPI_FLOAT, rank - 1, 0, MPI_COMM_WORLD, &status);
			}
		} else {
			if (rank > 0) {
				MPI_Recv(&current[idx(0, 0, N)], N, MPI_FLOAT, rank - 1, 0, MPI_COMM_WORLD, &status);
				MPI_Send(&current[idx(0, 1, N)], N, MPI_FLOAT, rank - 1, 1, MPI_COMM_WORLD);
			}
			if (rank < size - 1) {
				MPI_Recv(&current[idx(0, filas_local + 1,N)], N,MPI_FLOAT , rank + 1 , 1 ,MPI_COMM_WORLD , &status );
				MPI_Send(&current[idx(0, filas_local, N)], N, MPI_FLOAT, rank + 1, 0, MPI_COMM_WORLD);
			}
		}

		step(source_x, source_y,inicio_fila, filas_local, current, next);
		float local_diff = diff(inicio_fila, filas_local, current, next);

		MPI_Allreduce(&local_diff, &t_diff, 1, MPI_FLOAT, MPI_MAX, MPI_COMM_WORLD);
		if((rank == 0) && (it%(MAX_ITERATIONS/10)==0)){
			printf("%u: %f\n", it, t_diff);
		}

		float * swap = current;
		current = next;
		next = swap;
	}
	double stop = MPI_Wtime();
	if (rank == 0) {
		printf("Computing time %f s.\n", stop-start);
	}

	MPI_Gather(&current[idx(0, 1, N)], chunk, MPI_FLOAT, matriz_global, chunk, MPI_FLOAT, 0, MPI_COMM_WORLD);
	if (rank == 0) {
		write_png(matriz_global, MAX_ITERATIONS);
		free(matriz_global);
	}
	
	free(current);
	free(next);
	MPI_Finalize();
	return 0;
}
