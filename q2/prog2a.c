/**
 * Question 2 - Program 2A: Parallel Array Sum with Scatter & Reduce
 *
 * Description:
 *   Computes the sum of an array in parallel:
 *     - Root process (rank 0) initializes an array of N = 1,000,000 integers with arr[i] = i + 1.
 *     - Uses MPI_Scatter to distribute equal contiguous chunks (N/p) to all p processes.
 *     - Each process calculates its local chunk sum (using 64-bit integer to prevent overflow).
 *     - Uses MPI_Reduce with MPI_SUM to accumulate the global sum at root.
 *     - Root verifies the accumulated result against the closed-form formula N*(N+1)/2
 *       and prints PASS or FAIL.
 *     - MPI_Wtime() is used to benchmark the entire parallel section.
 *
 * Compilation: mpicc -O2 prog2a.c -o prog2a
 * Execution:   mpirun -np 1 ./prog2a
 *              mpirun -np 2 ./prog2a
 *              mpirun -np 4 ./prog2a
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define N 1000000

int main(int argc, char** argv) {
    int rank, size;
    int err;

    /* Initialize the MPI execution environment */
    err = MPI_Init(&argc, &argv);
    if (err != MPI_SUCCESS) {
        fprintf(stderr, "MPI_Init failed\n");
        return EXIT_FAILURE;
    }

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    /* Ensure N is divisible by p for equal chunk distribution */
    if (N % size != 0) {
        if (rank == 0) {
            fprintf(stderr, "Error: N (%d) must be evenly divisible by process count p (%d).\n", N, size);
        }
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        return EXIT_FAILURE;
    }

    int chunk_size = N / size;
    int* full_array = NULL;

    /* Allocate and initialize full array on root process */
    if (rank == 0) {
        full_array = (int*)malloc(N * sizeof(int));
        if (!full_array) {
            fprintf(stderr, "Root process failed to allocate %d integers.\n", N);
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
            return EXIT_FAILURE;
        }
        for (int i = 0; i < N; i++) {
            full_array[i] = i + 1;
        }
        printf("============================================================\n");
        printf("Program 2A: Parallel Array Sum (N = %d, p = %d)\n", N, size);
        printf("============================================================\n");
    }

    /* Allocate local buffer on each process to hold its assigned chunk */
    int* local_chunk = (int*)malloc(chunk_size * sizeof(int));
    if (!local_chunk) {
        fprintf(stderr, "Process %d failed to allocate local chunk of size %d.\n", rank, chunk_size);
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        return EXIT_FAILURE;
    }

    /* Synchronize all processes before starting parallel timing */
    MPI_Barrier(MPI_COMM_WORLD);
    double start_time = MPI_Wtime();

    /* Collective Operation 1: Scatter equal chunks of full_array from root to all processes */
    err = MPI_Scatter(
        full_array,          /* sendbuf (significant only at root) */
        chunk_size,          /* sendcount per process */
        MPI_INT,             /* sendtype */
        local_chunk,         /* recvbuf on each process */
        chunk_size,          /* recvcount on each process */
        MPI_INT,             /* recvtype */
        0,                   /* root rank */
        MPI_COMM_WORLD       /* communicator */
    );
    if (err != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Scatter failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, err);
    }

    /* Local Computation: Calculate partial sum over the received chunk */
    long long local_sum = 0;
    for (int i = 0; i < chunk_size; i++) {
        local_sum += local_chunk[i];
    }

    /* Collective Operation 2: Reduce all partial sums to root using MPI_SUM */
    long long global_sum = 0;
    err = MPI_Reduce(
        &local_sum,          /* sendbuf: local partial sum */
        &global_sum,         /* recvbuf: global accumulated sum (at root) */
        1,                   /* count */
        MPI_LONG_LONG,       /* datatype (64-bit to prevent overflow) */
        MPI_SUM,             /* reduction operation */
        0,                   /* root rank */
        MPI_COMM_WORLD       /* communicator */
    );
    if (err != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Reduce failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, err);
    }

    /* Stop timing the parallel section */
    double end_time = MPI_Wtime();
    double elapsed_time = end_time - start_time;

    /* Root process performs verification and reports metrics */
    if (rank == 0) {
        long long expected_sum = ((long long)N * ((long long)N + 1LL)) / 2LL;
        printf("Global Sum Computed : %lld\n", global_sum);
        printf("Expected Sum (N*(N+1)/2): %lld\n", expected_sum);
        printf("Parallel Elapsed Time: %.6f seconds\n", elapsed_time);

        if (global_sum == expected_sum) {
            printf("Verification Result : PASS\n");
        } else {
            printf("Verification Result : FAIL\n");
        }
        printf("============================================================\n\n");
        free(full_array);
    }

    free(local_chunk);
    MPI_Finalize();
    return EXIT_SUCCESS;
}
