/**
 * Question 2 - Program 2C: Matrix-Vector Multiplication with Scatter & Gather
 *
 * Description:
 *   Performs parallel matrix-vector multiplication y = A * x:
 *     - Root initializes an M x M matrix A (where M = 8) with A[i][j] = i + j,
 *       and a vector x of size M with x[i] = i + 1.
 *     - Root broadcasts the entire vector x to all processes using MPI_Bcast.
 *     - Root uses MPI_Scatter to distribute rows of A equally among all processes
 *       (each process receives M/p rows, i.e., (M/p)*M elements).
 *     - Each process multiplies its assigned rows by vector x to produce a local result.
 *     - Uses MPI_Gather to collect all local result vectors at root into the final y.
 *     - Root prints the full result vector y and verifies against serial multiplication.
 *
 * Compilation: mpicc -O2 prog2c.c -o prog2c
 * Execution:   mpirun -np 2 ./prog2c
 *              mpirun -np 4 ./prog2c
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define M 8

int main(int argc, char** argv) {
    int rank, size;
    int err;

    /* Initialize MPI execution environment */
    err = MPI_Init(&argc, &argv);
    if (err != MPI_SUCCESS) {
        fprintf(stderr, "MPI_Init failed\n");
        return EXIT_FAILURE;
    }

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    /* Validate that M is evenly divisible by p */
    if (M % size != 0) {
        if (rank == 0) {
            fprintf(stderr, "Error: Matrix dimension M (%d) must be divisible by p (%d).\n", M, size);
            fprintf(stderr, "Run with p = 2 or p = 4.\n");
        }
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        return EXIT_FAILURE;
    }

    int rows_per_proc = M / size;

    /* Data structures */
    int A[M][M];            /* Full matrix (initialized at root) */
    int x[M];               /* Full vector x (broadcast to all) */
    int local_A[rows_per_proc][M]; /* Sub-matrix of assigned rows on each rank */
    int local_y[rows_per_proc];    /* Local result vector */
    int y[M];               /* Final result vector gathered at root */

    /* Root process initializes matrix A and vector x */
    if (rank == 0) {
        printf("============================================================\n");
        printf("Program 2C: Parallel Matrix-Vector Multiplication y = A * x (M = %d, p = %d)\n", M, size);
        printf("============================================================\n");

        for (int i = 0; i < M; i++) {
            x[i] = i + 1;
            for (int j = 0; j < M; j++) {
                A[i][j] = i + j;
            }
        }

        printf("Matrix A (%dx%d):\n", M, M);
        for (int i = 0; i < M; i++) {
            printf("  [ ");
            for (int j = 0; j < M; j++) {
                printf("%2d ", A[i][j]);
            }
            printf("]\n");
        }

        printf("Vector x (%d):\n  [ ", M);
        for (int i = 0; i < M; i++) {
            printf("%2d ", x[i]);
        }
        printf("]\n------------------------------------------------------------\n");
    }

    /* Collective Operation 1: Broadcast entire vector x to all processes */
    err = MPI_Bcast(
        x,                   /* buffer containing vector x */
        M,                   /* count: M elements */
        MPI_INT,             /* datatype */
        0,                   /* root rank */
        MPI_COMM_WORLD       /* communicator */
    );
    if (err != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Bcast failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, err);
    }

    /* Collective Operation 2: Scatter rows of matrix A equally among all processes */
    err = MPI_Scatter(
        A,                               /* sendbuf: full matrix A at root */
        rows_per_proc * M,               /* sendcount per process: (M/p) * M integers */
        MPI_INT,                         /* sendtype */
        local_A,                         /* recvbuf: local rows */
        rows_per_proc * M,               /* recvcount */
        MPI_INT,                         /* recvtype */
        0,                               /* root rank */
        MPI_COMM_WORLD                   /* communicator */
    );
    if (err != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Scatter failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, err);
    }

    /* Local Computation: Each process multiplies its assigned rows with vector x */
    for (int r = 0; r < rows_per_proc; r++) {
        local_y[r] = 0;
        for (int c = 0; c < M; c++) {
            local_y[r] += local_A[r][c] * x[c];
        }
    }

    /* Collective Operation 3: Gather local results into global result vector y at root */
    err = MPI_Gather(
        local_y,                         /* sendbuf: local partial result vector */
        rows_per_proc,                   /* sendcount: M/p integers */
        MPI_INT,                         /* sendtype */
        y,                               /* recvbuf: final vector y at root */
        rows_per_proc,                   /* recvcount from each process */
        MPI_INT,                         /* recvtype */
        0,                               /* root rank */
        MPI_COMM_WORLD                   /* communicator */
    );
    if (err != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Gather failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, err);
    }

    /* Root process prints result vector and performs serial verification */
    if (rank == 0) {
        printf("Computed Parallel Result Vector y = A * x:\n  [ ");
        for (int i = 0; i < M; i++) {
            printf("%d ", y[i]);
        }
        printf("]\n");

        /* Serial computation for comparison */
        int serial_y[M];
        int match = 1;
        for (int i = 0; i < M; i++) {
            serial_y[i] = 0;
            for (int j = 0; j < M; j++) {
                serial_y[i] += A[i][j] * x[j];
            }
            if (serial_y[i] != y[i]) {
                match = 0;
            }
        }

        printf("Serial Verification Vector y_serial:\n  [ ");
        for (int i = 0; i < M; i++) {
            printf("%d ", serial_y[i]);
        }
        printf("]\n");

        if (match) {
            printf("Verification Status: PASS (Parallel matches Serial exactly)\n");
        } else {
            printf("Verification Status: FAIL (Mismatch detected)\n");
        }
        printf("============================================================\n\n");
    }

    MPI_Finalize();
    return EXIT_SUCCESS;
}
