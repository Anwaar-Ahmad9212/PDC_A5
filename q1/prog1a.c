/**
 * Question 1 - Program 1A: Point-to-Point Message Chain
 * 
 * Description:
 *   An MPI program running with exactly 4 processes that passes a token
 *   along a linear chain:
 *     Process 0: initializes x = 42, sends x to Process 1.
 *     Process 1: receives x (42), multiplies by 2 (84), sends to Process 2.
 *     Process 2: receives 84, adds 10 (94), sends to Process 3.
 *     Process 3: receives 94, prints the final value.
 *
 * Expected chain: 42 -> 84 -> 94 -> printed by Process 3.
 * Compilation: mpicc -O2 prog1a.c -o prog1a
 * Execution:   mpirun -np 4 ./prog1a
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define TAG_P0_TO_P1 101
#define TAG_P1_TO_P2 102
#define TAG_P2_TO_P3 103

int main(int argc, char** argv) {
    int rank, size;
    int err;

    /* Initialize the MPI execution environment */
    err = MPI_Init(&argc, &argv);
    if (err != MPI_SUCCESS) {
        fprintf(stderr, "Error initializing MPI!\n");
        MPI_Abort(MPI_COMM_WORLD, err);
        return EXIT_FAILURE;
    }

    /* Retrieve the unique rank ID of the current process within the communicator */
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);

    /* Retrieve the total number of processes launched in the communicator */
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    /* Validate that exactly 4 processes are running as per requirement */
    if (size != 4) {
        if (rank == 0) {
            fprintf(stderr, "Fatal Error: Program 1A requires exactly 4 processes, but received %d.\n", size);
            fprintf(stderr, "Usage: mpirun -np 4 ./prog1a\n");
        }
        /* Abort all MPI processes if process count requirement is not satisfied */
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        return EXIT_FAILURE;
    }

    MPI_Status status;

    if (rank == 0) {
        int x = 42;
        printf("[Process 0] Initialized x = %d\n", x);
        printf("[Process 0] Sending %d to Process 1 with tag %d\n", x, TAG_P0_TO_P1);
        fflush(stdout);

        /* Blocking send of single integer x from rank 0 to rank 1 */
        err = MPI_Send(&x, 1, MPI_INT, 1, TAG_P0_TO_P1, MPI_COMM_WORLD);
        if (err != MPI_SUCCESS) {
            fprintf(stderr, "[Process 0] MPI_Send failed with error %d\n", err);
            MPI_Abort(MPI_COMM_WORLD, err);
        }
    } 
    else if (rank == 1) {
        int received_val;

        /* Blocking receive: wait for integer message from rank 0 */
        err = MPI_Recv(&received_val, 1, MPI_INT, 0, TAG_P0_TO_P1, MPI_COMM_WORLD, &status);
        if (err != MPI_SUCCESS) {
            fprintf(stderr, "[Process 1] MPI_Recv failed with error %d\n", err);
            MPI_Abort(MPI_COMM_WORLD, err);
        }

        int computed_val = received_val * 2;
        printf("[Process 1] Received %d from Process 0 | Multiplied by 2 -> Sending %d to Process 2 with tag %d\n",
               received_val, computed_val, TAG_P1_TO_P2);
        fflush(stdout);

        /* Blocking send of multiplied value from rank 1 to rank 2 */
        err = MPI_Send(&computed_val, 1, MPI_INT, 2, TAG_P1_TO_P2, MPI_COMM_WORLD);
        if (err != MPI_SUCCESS) {
            fprintf(stderr, "[Process 1] MPI_Send failed with error %d\n", err);
            MPI_Abort(MPI_COMM_WORLD, err);
        }
    } 
    else if (rank == 2) {
        int received_val;

        /* Blocking receive: wait for integer message from rank 1 */
        err = MPI_Recv(&received_val, 1, MPI_INT, 1, TAG_P1_TO_P2, MPI_COMM_WORLD, &status);
        if (err != MPI_SUCCESS) {
            fprintf(stderr, "[Process 2] MPI_Recv failed with error %d\n", err);
            MPI_Abort(MPI_COMM_WORLD, err);
        }

        int computed_val = received_val + 10;
        printf("[Process 2] Received %d from Process 1 | Added 10 -> Sending %d to Process 3 with tag %d\n",
               received_val, computed_val, TAG_P2_TO_P3);
        fflush(stdout);

        /* Blocking send of updated value from rank 2 to rank 3 */
        err = MPI_Send(&computed_val, 1, MPI_INT, 3, TAG_P2_TO_P3, MPI_COMM_WORLD);
        if (err != MPI_SUCCESS) {
            fprintf(stderr, "[Process 2] MPI_Send failed with error %d\n", err);
            MPI_Abort(MPI_COMM_WORLD, err);
        }
    } 
    else if (rank == 3) {
        int final_val;

        /* Blocking receive: wait for final integer message from rank 2 */
        err = MPI_Recv(&final_val, 1, MPI_INT, 2, TAG_P2_TO_P3, MPI_COMM_WORLD, &status);
        if (err != MPI_SUCCESS) {
            fprintf(stderr, "[Process 3] MPI_Recv failed with error %d\n", err);
            MPI_Abort(MPI_COMM_WORLD, err);
        }

        printf("[Process 3] Received %d from Process 2 | FINAL VALUE PRINTED: %d\n", final_val, final_val);
        printf("[Process 3] Message chain successfully completed: 42 -> 84 -> 94 -> P3!\n");
        fflush(stdout);
    }

    /* Clean up all MPI internal state and terminate MPI communication cleanly */
    MPI_Finalize();
    return EXIT_SUCCESS;
}
