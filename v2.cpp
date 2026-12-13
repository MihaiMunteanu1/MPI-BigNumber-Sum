// Lab 3, V2: sum of two large numbers with MPI (Scatter / Gather).
// A large number is an array of digits, with the least significant digit at position 0
// (e.g. 123 -> t[0]=3, t[1]=2, t[2]=1).
//
// Build: mpicxx -O2 -o v2 v2.cpp
// Run:   mpirun -np 4 --hostfile hosts4 $N ./v2
// Input: Nr1.txt and Nr2.txt (number of digits on the first line, then the digits)
// Output: Nr3.txt

#include <mpi.h>
#include <iostream>
#include <fstream>
#include <string>
#include <algorithm>
using namespace std;

void run(int rank, int p, const string& file1_path, const string& file2_path, const string& result_path) {
    int *a = NULL, *b = NULL, *sum = NULL;   // full arrays, only on rank 0
    int N_1 = 0, N_2 = 0, N = 0;
    int chunk_size = 0;                      // how many digits each rank gets
    int NOrig = 0;                           // real number of digits, before padding

    // all ranks start the timer at the same moment
    MPI_Barrier(MPI_COMM_WORLD);
    double start_time = MPI_Wtime();

    // 1. Reading: only rank 0
    if (rank == 0) {
        ifstream f1(file1_path.c_str()), f2(file2_path.c_str());
        if (!f1 || !f2) {
            cerr << "Cannot open input files\n";
            MPI_Abort(MPI_COMM_WORLD, 1);
        }

        f1 >> N_1;                           // first value in the file = number of digits
        f2 >> N_2;
        N = max(N_1, N_2);

        // N must be divisible by p, so every rank gets the same number of digits;
        // if it is not, N is increased and the extra positions are filled with 0
        NOrig = N;
        if (N % p != 0)
            N += p - (N % p);

        a = new int[N]();                    // () fills the array with 0, so the padding is automatic
        b = new int[N]();
        for (int i = 0; i < N_1; i++) f1 >> a[i];
        for (int i = 0; i < N_2; i++) f2 >> b[i];
        f1.close();
        f2.close();

        sum = new int[N + 1]();              // +1 for a possible final carry
        chunk_size = N / p;
    }
    double read_time = MPI_Wtime() - start_time;

    // 2. Rank 0 sends chunk_size to all ranks (Bcast: root 0 sends, the others receive)
    MPI_Bcast(&chunk_size, 1, MPI_INT, 0, MPI_COMM_WORLD);

    // every rank allocates space only for its own chunk
    int *local_a = new int[chunk_size]();
    int *local_b = new int[chunk_size]();
    int *local_sum = new int[chunk_size]();

    // 3. Scatter: rank 0 splits 'a' and 'b' into p chunks of chunk_size digits
    //    and sends chunk k to rank k (rank 0 keeps the first chunk)
    MPI_Scatter(a, chunk_size, MPI_INT, local_a, chunk_size, MPI_INT, 0, MPI_COMM_WORLD);
    MPI_Scatter(b, chunk_size, MPI_INT, local_b, chunk_size, MPI_INT, 0, MPI_COMM_WORLD);
    // now rank 0 has digits 0..chunk-1, rank 1 has chunk..2*chunk-1, and so on

    // 4. Addition: rank k needs the carry from rank k-1 (rank 0 starts with carry 0)
    int carry = 0;
    if (rank > 0) {
        MPI_Recv(&carry, 1, MPI_INT, rank - 1, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }

    // usual digit-by-digit addition on this rank's chunk
    for (int i = 0; i < chunk_size; i++) {
        int s = local_a[i] + local_b[i] + carry;
        local_sum[i] = s % 10;               // digit of the result
        carry = s / 10;                      // carry for the next digit (0 or 1)
    }

    // send the carry to the next rank (the last rank has no one to send it to)
    if (rank < p - 1) {
        MPI_Send(&carry, 1, MPI_INT, rank + 1, 0, MPI_COMM_WORLD);
    }
    // Because of the carry, rank k starts only after rank k-1 is done,
    // so the additions run one after another, not in parallel.

    // 5. Gather: every rank sends local_sum, and rank 0 puts the chunks in order in 'sum'
    //    (the chunk of rank k at index k*chunk). All ranks call it; only rank 0 receives.
    MPI_Gather(local_sum, chunk_size, MPI_INT, sum, chunk_size, MPI_INT, 0, MPI_COMM_WORLD);

    // 6. Final carry: only the last rank knows it. It broadcasts it so that rank 0 receives it.
    //    All ranks call Bcast; root p-1 sends, the others receive.
    int final_carry = carry;
    if (p > 1)
        MPI_Bcast(&final_carry, 1, MPI_INT, p - 1, MPI_COMM_WORLD);

    MPI_Barrier(MPI_COMM_WORLD);             // wait for all ranks, then stop the timer
    double end_time = MPI_Wtime();

    // 7. Writing: only rank 0
    if (rank == 0) {
        int size = N;
        if (final_carry > 0) {               // the carry becomes a new most significant digit
            sum[NOrig] = final_carry;
            size = NOrig + 1;
        }

        // skip the zeros at the end (added by the padding)
        int total_digits = 1;
        for (int i = size - 1; i >= 0; i--)
            if (sum[i] != 0) { total_digits = i + 1; break; }

        ofstream fout(result_path.c_str());
        if (!fout) {
            cerr << "Cannot open output file\n";
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        for (int i = 0; i < total_digits; i++)
            fout << sum[i] << " ";
        fout << "\n";
        fout.close();

        cout << "Processes: " << p << " | digits: " << NOrig << "\n";
        cout << "Time reading: " << read_time * 1000.0 << " ms\n";
        cout << "Total time: " << (end_time - start_time) * 1000.0 << " ms\n";
    }

    delete[] local_a;
    delete[] local_b;
    delete[] local_sum;
    if (rank == 0) {
        delete[] a;
        delete[] b;
        delete[] sum;
    }
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int rank, p;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);    // id of this process (0, 1, 2, ...)
    MPI_Comm_size(MPI_COMM_WORLD, &p);       // total number of processes

    run(rank, p, "Nr1.txt", "Nr2.txt", "Nr3.txt");

    MPI_Finalize();
    return 0;
}
