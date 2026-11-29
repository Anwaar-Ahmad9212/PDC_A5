/**
 * Question 1 - Program 1B (Version 1): Ring with Blocking Sends (Deadlock Fixed)
 *
 * Description:
 *   Processes arranged in a logical ring of size p:
 *     - Each process sends its own rank to next process: (rank + 1) % p
 *     - Each process receives a value from previous process: (rank - 1 + p) % p
 *   Implemented using blocking MPI_Send and MPI_Recv.
 *
 * Deadlock Avoidance Strategy:
 *   If every process executes MPI_Send simultaneously, all processes may block waiting
 *   for internal buffer availability or matching receives, resulting in circular wait
 *   deadlock (Coffman condition).
 *   To eliminate circular wait:
 *     - Even-ranked processes (rank % 2 == 0) send first to P_next, then receive from P_prev.
 *     - Odd-ranked processes (rank % 2 != 0) receive first from P_prev, then send to P_next.
 *   This ensures every active sender is paired with a matching active receiver.
 *
 * Output format:
 *   "Process <rank>: sent <sent> to P<next>, received <val> from P<prev>"
 *
 * Compilation: mpicc -O2 prog1b_blocking.c -o prog1b_blocking
 * Execution:   mpirun -np 4 ./prog1b_blocking
 *              mpirun -np 6 ./prog1b_blocking
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define TAG_RING 201

int main(int argc, char** argv) {
    int rank, size;
    int err;

    /* Initialize MPI environment */
    err = MPI_Init(&argc, &argv);
    if (err != MPI_SUCCESS) {
        fprintf(stderr, "MPI_Init failed\n");
        return EXIT_FAILURE;
    }

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size < 2) {
        if (rank == 0) {
            fprintf(stderr, "Ring topology requires at least 2 processes. Run with p=4 or p=6.\n");
        }
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        return EXIT_FAILURE;
    }

    /* Determine ring neighbors */
    int next_rank = (rank + 1) % size;
    int prev_rank = (rank - 1 + size) % size;

    int send_val = rank;
    int recv_val = -1;
    MPI_Status status;

    /* Deadlock-Free Blocking Ordering Strategy:
     * Even ranks send first, then receive.
     * Odd ranks receive first, then send.
     */
    if (rank % 2 == 0) {
        /* Send to next process in the ring */
        err = MPI_Send(&send_val, 1, MPI_INT, next_rank, TAG_RING, MPI_COMM_WORLD);
        if (err != MPI_SUCCESS) {
            fprintf(stderr, "Process %d failed MPI_Send to %d\n", rank, next_rank);
            MPI_Abort(MPI_COMM_WORLD, err);
        }

        /* Receive from previous process in the ring */
        err = MPI_Recv(&recv_val, 1, MPI_INT, prev_rank, TAG_RING, MPI_COMM_WORLD, &status);
        if (err != MPI_SUCCESS) {
            fprintf(stderr, "Process %d failed MPI_Recv from %d\n", rank, prev_rank);
            MPI_Abort(MPI_COMM_WORLD, err);
        }
    } else {
        /* Odd rank: Receive first to unblock even-rank sender */
        err = MPI_Recv(&recv_val, 1, MPI_INT, prev_rank, TAG_RING, MPI_COMM_WORLD, &status);
        if (err != MPI_SUCCESS) {
            fprintf(stderr, "Process %d failed MPI_Recv from %d\n", rank, prev_rank);
            MPI_Abort(MPI_COMM_WORLD, err);
        }

        /* Then send to next process */
        err = MPI_Send(&send_val, 1, MPI_INT, next_rank, TAG_RING, MPI_COMM_WORLD);
        if (err != MPI_SUCCESS) {
            fprintf(stderr, "Process %d failed MPI_Send to %d\n", rank, next_rank);
            MPI_Abort(MPI_COMM_WORLD, err);
        }
    }

    /* Print required exact format */
    printf("Process %d: sent %d to P%d, received %d from P%d\n",
           rank, send_val, next_rank, recv_val, prev_rank);
    fflush(stdout);

    /* Barrier synchronization to ensure all processes have completed output */
    MPI_Barrier(MPI_COMM_WORLD);

    MPI_Finalize();
    return EXIT_SUCCESS;
}
