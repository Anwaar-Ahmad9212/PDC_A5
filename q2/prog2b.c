/**
 * Question 2 - Program 2B: Broadcast + Gather: Distributed Prime Counter
 *
 * Description:
 *   Counts the number of prime numbers in range [a, b] in parallel:
 *     - Root process (rank 0) reads two integers a and b from command-line arguments.
 *     - Root broadcasts both values to all processes using ONE MPI_Bcast call
 *       by packing them into a 2-element array: int range[2] = {a, b}.
 *     - Each process determines its assigned sub-range:
 *         process r checks integers in [a + r*chunk, a + (r+1)*chunk - 1].
 *     - Each process counts primes in its assigned range.
 *     - Uses MPI_Gather to collect all local prime counts at root into counts[p].
 *     - Root prints each process's local count, followed by the verified total:
 *       "Total primes between <a> and <b>: <total>".
 *
 * Compilation: mpicc -O2 prog2b.c -o prog2b -lm
 * Execution:   mpirun -np 4 ./prog2b 2 100000
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>

/* Fast single-number primality test */
static inline bool is_prime(long long n) {
    if (n < 2) return false;
    if (n == 2 || n == 3) return true;
    if (n % 2 == 0 || n % 3 == 0) return false;
    for (long long i = 5; i * i <= n; i += 6) {
        if (n % i == 0 || n % (i + 2) == 0) return false;
    }
    return true;
}

int main(int argc, char** argv) {
    int rank, size;
    int err;

    /* Initialize MPI */
    err = MPI_Init(&argc, &argv);
    if (err != MPI_SUCCESS) {
        fprintf(stderr, "MPI_Init failed\n");
        return EXIT_FAILURE;
    }

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int range[2]; /* Packed 2-element array: range[0] = a, range[1] = b */

    if (rank == 0) {
        /* Default range [2, 100000] if CLI arguments are not provided */
        int a = 2;
        int b = 100000;
        if (argc >= 3) {
            a = atoi(argv[1]);
            b = atoi(argv[2]);
        }
        if (a > b || a < 0) {
            fprintf(stderr, "Invalid range: [%d, %d]\n", a, b);
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
            return EXIT_FAILURE;
        }
        range[0] = a;
        range[1] = b;

        printf("============================================================\n");
        printf("Program 2B: Distributed Prime Counter [Range: %d to %d, p = %d]\n", a, b, size);
        printf("============================================================\n");
    }

    /* Collective Operation 1: Broadcast packed 2-element array from root to all processes */
    err = MPI_Bcast(
        range,               /* buffer containing [a, b] */
        2,                   /* count: exactly 2 integers */
        MPI_INT,             /* datatype */
        0,                   /* root rank */
        MPI_COMM_WORLD       /* communicator */
    );
    if (err != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Bcast failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, err);
    }

    int a = range[0];
    int b = range[1];
    long long total_numbers = (long long)b - a + 1;
    long long chunk = total_numbers / size;

    /* Compute process r's assigned sub-range: [sub_start, sub_end] */
    long long sub_start = a + rank * chunk;
    long long sub_end = (rank == size - 1) ? b : (a + (rank + 1) * chunk - 1);

    /* Local computation: Count primes in process's assigned sub-range */
    int local_count = 0;
    for (long long num = sub_start; num <= sub_end; num++) {
        if (is_prime(num)) {
            local_count++;
        }
    }

    /* Allocate buffer at root to gather local counts from all processes */
    int* counts = NULL;
    if (rank == 0) {
        counts = (int*)malloc(size * sizeof(int));
        if (!counts) {
            fprintf(stderr, "Root failed to allocate counts buffer\n");
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
            return EXIT_FAILURE;
        }
    }

    /* Collective Operation 2: Gather all local counts at root */
    err = MPI_Gather(
        &local_count,        /* sendbuf: local prime count */
        1,                   /* sendcount per process */
        MPI_INT,             /* sendtype */
        counts,              /* recvbuf: array of size p at root */
        1,                   /* recvcount from each process */
        MPI_INT,             /* recvtype */
        0,                   /* root rank */
        MPI_COMM_WORLD       /* communicator */
    );
    if (err != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Gather failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, err);
    }

    /* Root prints local count for each process and total verified prime count */
    if (rank == 0) {
        int total_primes = 0;
        for (int r = 0; r < size; r++) {
            long long r_start = a + r * chunk;
            long long r_end = (r == size - 1) ? b : (a + (r + 1) * chunk - 1);
            printf("Process %d: range [%lld, %lld] -> Local prime count = %d\n",
                   r, r_start, r_end, counts[r]);
            total_primes += counts[r];
        }

        printf("------------------------------------------------------------\n");
        printf("Total primes between %d and %d: %d\n", a, b, total_primes);
        
        /* Known prime count check for [2, 100000] = 9592 */
        if (a == 2 && b == 100000) {
            printf("Known Reference Count: 9592 -> Status: %s\n",
                   (total_primes == 9592) ? "VERIFIED (PASS)" : "FAIL");
        }
        printf("============================================================\n\n");
        free(counts);
    }

    MPI_Finalize();
    return EXIT_SUCCESS;
}
