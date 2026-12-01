#include <cstdio>
#include <mpi.h>

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size < 4) {
        if (rank == 0) {
            std::fprintf(stderr, "Run with at least four MPI processes.\n");
        }
        MPI_Finalize();
        return 1;
    }

    int x = 30;
    int y;
    if (rank == 1) {
        std::puts("Rank 1 is sending to rank 3");
        std::fflush(stdout);
        MPI_Ssend(&x, 1, MPI_INT, 3, 0, MPI_COMM_WORLD);
    } else if (rank == 3) {
#ifdef MISMATCH
        int source = 2;  // Rank 2 never sends a message.
#else
        int source = 1;
#endif
        std::printf("Rank 3 is waiting for rank %d\n", source);
        std::fflush(stdout);
        MPI_Recv(&y, 1, MPI_INT, source, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        std::printf("Rank 3 received y = %d\n", y);
    }

    MPI_Finalize();
    return 0;
}
