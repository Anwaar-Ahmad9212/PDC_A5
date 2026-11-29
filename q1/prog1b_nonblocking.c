/**
 * Question 1 - Program 1B (Version 2): Ring with Non-Blocking Sends (Safe)
 *
 * Description:
 *   Processes arranged in a logical ring of size p:
 *     - Each process sends its own rank to next process: (rank + 1) % p
 *     - Each process receives a value from previous process: (rank - 1 + p) % p
 *   Implemented using non-blocking MPI_Isend and MPI_Irecv followed by MPI_Waitall.
 *
 * Safety & Deadlock Prevention:
 *   MPI_Irecv and MPI_Isend return immediately after posting communication requests.
 *   Because operations are initiated asynchronously without waiting for data transfer
 *   completion, no process is blocked waiting on another, eliminating circular dependency
 *   deadlock completely regardless of process order or whether p is even or odd.
 *
 * Output format:
 *   Identical to Version 1:
 *   "Process <rank>: sent <sent> to P<next>, received <val> from P<prev>"
 *
 * Compilation: mpicc -O2 prog1b_nonblocking.c -o prog1b_nonblocking
 * Execution:   mpirun -np 4 ./prog1b_nonblocking
 *              mpirun -np 6 ./prog1b_nonblocking
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define TAG_RING 202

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

    if (size < 2) {
        if (rank == 0) {
            fprintf(stderr, "Ring topology requires at least 2 processes. Run with p=4 or p=6.\n");
        }
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        return EXIT_FAILURE;
    }

    /* Compute logical neighbors in ring */
    int next_rank = (rank + 1) % size;
    int prev_rank = (rank - 1 + size) % size;

    int send_val = rank;
    int recv_val = -1;

    MPI_Request requests[2];
    MPI_Status statuses[2];

    /* Post asynchronous non-blocking receive from previous neighbor (P_prev) */
    err = MPI_Irecv(&recv_val, 1, MPI_INT, prev_rank, TAG_RING, MPI_COMM_WORLD, &requests[0]);
    if (err != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Irecv failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, err);
    }

    /* Post asynchronous non-blocking send to next neighbor (P_next) */
    err = MPI_Isend(&send_val, 1, MPI_INT, next_rank, TAG_RING, MPI_COMM_WORLD, &requests[1]);
    if (err != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Isend failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, err);
    }

    /* Wait for both non-blocking operations (receive and send) to complete safely */
    err = MPI_Waitall(2, requests, statuses);
    if (err != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Waitall failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, err);
    }

    /* Print required exact format */
    printf("Process %d: sent %d to P%d, received %d from P%d\n",
           rank, send_val, next_rank, recv_val, prev_rank);
    fflush(stdout);

    /* Clean synchronization barrier before exit */
    MPI_Barrier(MPI_COMM_WORLD);

    MPI_Finalize();
    return EXIT_SUCCESS;
}
