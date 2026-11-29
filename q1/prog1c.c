/**
 * Question 1 - Program 1C: Bidirectional Exchange (All-to-All using MPI_Send & MPI_Recv)
 *
 * Description:
 *   Write an MPI program where every process exchanges data with every other process
 *   (all-to-all pattern) using ONLY MPI_Send and MPI_Recv:
 *     - Each process starts with an array local_data[] where:
 *         local_data[i] = rank * 10 + i  for i = 0..p-1
 *     - Each process sends local_data[j] to process j, for all j != rank.
 *     - Each process receives one integer from every other process and stores it in recv_buf[j].
 *     - For j == rank: recv_buf[rank] = local_data[rank].
 *     - After all exchanges, each process prints its full recv_buf[].
 *     - Run with p = 3 and verify that process j's recv_buf[i] equals i * 10 + j.
 *
 * Deadlock-Free Strategy:
 *   Uncoordinated concurrent blocking calls across an all-to-all topology inevitably lead
 *   to circular wait if all processes execute MPI_Send simultaneously.
 *   To guarantee deadlock freedom for any process count p (including odd numbers like p=3):
 *   We order communications through deterministic pairwise interaction rounds:
 *   For every distinct pair of processes (rank, peer) with peer in 0..p-1:
 *     If rank < peer:
 *       Process 'rank' SENDS local_data[peer] to 'peer', then RECEIVES from 'peer'.
 *     Else if rank > peer:
 *       Process 'rank' RECEIVES from 'peer', then SENDS local_data[peer] to 'peer'.
 *   Because the lower rank always sends first and higher rank always receives first,
 *   there is strictly no circular dependency cycle. Every active sender is met by an
 *   active receiver, guaranteeing deadlock-free execution.
 *
 * Compilation: mpicc -O2 prog1c.c -o prog1c
 * Execution:   mpirun -np 3 ./prog1c
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define BASE_TAG 300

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

    /* Allocate local data and receive buffer dynamically based on p */
    int* local_data = (int*)malloc(size * sizeof(int));
    int* recv_buf = (int*)malloc(size * sizeof(int));
    if (!local_data || !recv_buf) {
        fprintf(stderr, "Process %d: Memory allocation failed!\n", rank);
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        return EXIT_FAILURE;
    }

    /* Initialize local_data: local_data[i] = rank * 10 + i */
    for (int i = 0; i < size; i++) {
        local_data[i] = rank * 10 + i;
    }

    /* Self-copy for diagonal entry (j == rank) */
    recv_buf[rank] = local_data[rank];

    /* Deadlock-Free Pairwise Exchange Schedule:
     * For each peer, apply strict ordering based on process ranks:
     *   lower rank sends first, then receives;
     *   higher rank receives first, then sends.
     */
    for (int peer = 0; peer < size; peer++) {
        if (peer == rank) {
            continue; /* Skip communication with self */
        }

        MPI_Status status;
        int tag = BASE_TAG + (rank < peer ? (rank * size + peer) : (peer * size + rank));

        if (rank < peer) {
            /* Lower rank: Send data destined for peer */
            err = MPI_Send(&local_data[peer], 1, MPI_INT, peer, tag, MPI_COMM_WORLD);
            if (err != MPI_SUCCESS) {
                fprintf(stderr, "Process %d: Error sending to %d\n", rank, peer);
                MPI_Abort(MPI_COMM_WORLD, err);
            }

            /* Then receive peer's data destined for rank */
            err = MPI_Recv(&recv_buf[peer], 1, MPI_INT, peer, tag, MPI_COMM_WORLD, &status);
            if (err != MPI_SUCCESS) {
                fprintf(stderr, "Process %d: Error receiving from %d\n", rank, peer);
                MPI_Abort(MPI_COMM_WORLD, err);
            }
        } else {
            /* Higher rank: Receive first from lower rank */
            err = MPI_Recv(&recv_buf[peer], 1, MPI_INT, peer, tag, MPI_COMM_WORLD, &status);
            if (err != MPI_SUCCESS) {
                fprintf(stderr, "Process %d: Error receiving from %d\n", rank, peer);
                MPI_Abort(MPI_COMM_WORLD, err);
            }

            /* Then send data destined for lower rank */
            err = MPI_Send(&local_data[peer], 1, MPI_INT, peer, tag, MPI_COMM_WORLD);
            if (err != MPI_SUCCESS) {
                fprintf(stderr, "Process %d: Error sending to %d\n", rank, peer);
                MPI_Abort(MPI_COMM_WORLD, err);
            }
        }
    }

    /* Barrier to synchronize all processes before printing results */
    MPI_Barrier(MPI_COMM_WORLD);

    /* Print full receive buffer for each process */
    for (int r = 0; r < size; r++) {
        if (rank == r) {
            printf("Process %d recv_buf: [", rank);
            for (int i = 0; i < size; i++) {
                printf("%d%s", recv_buf[i], (i == size - 1) ? "" : ", ");
            }
            printf("]\n");

            /* Verification: verify that process j's recv_buf[i] equals i * 10 + j */
            int all_correct = 1;
            for (int i = 0; i < size; i++) {
                int expected = i * 10 + rank;
                if (recv_buf[i] != expected) {
                    all_correct = 0;
                    printf("  --> Verification mismatch at index %d: expected %d, got %d\n",
                           i, expected, recv_buf[i]);
                }
            }
            if (all_correct) {
                printf("  --> Verification PASSED: All elements match expected formula (recv_buf[i] == i * 10 + rank)\n");
            }
            fflush(stdout);
        }
        MPI_Barrier(MPI_COMM_WORLD);
    }

    /* Free allocated memory and finalize */
    free(local_data);
    free(recv_buf);

    MPI_Finalize();
    return EXIT_SUCCESS;
}
