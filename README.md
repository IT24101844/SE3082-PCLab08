# Lab 06 — MPI

This walkthrough covers Exercises 0–7. The examples use C for the sum and π
programs and C++ for the two message exercises from the starter repository.

## Setup on Windows with Ubuntu WSL, or on Ubuntu

Open the Ubuntu terminal and run these commands if you need to install MPI and
the plotting dependency.

```bash
sudo apt update
sudo apt install -y build-essential openmpi-bin libopenmpi-dev python3-matplotlib
```

Extract the ZIP and go into the extracted `MPI_Lab_06` directory. Run `make` there.
If you are in WSL, a Windows folder such as Downloads can be reached through
`/mnt/c/Users/<Windows-username>/Downloads`.

```bash
make
```

`mpicc` compiles C source with MPI. `mpicxx` compiles C++ source with MPI.
`mpirun -np 4` starts four **processes**, numbered 0, 1, 2 and 3. The number of
processes can differ from the number of physical computers. If Open MPI reports
too few slots on your local machine, use `mpirun --oversubscribe -np 4 ...` or
choose a smaller process count for a timing experiment.

## Exercises 0 and 1 — Lecture activities and repository

```bash
mpirun -np 4 ./build/hello_mpi
mpirun -np 4 ./build/messages1
mpirun -np 4 ./build/message2
```

- The hello program prints each rank and its host. The rank lines can appear in any order.
- In the first message program, rank 1 sends the integer `x = 30` and rank 3 receives it into `y`.
- In the second, rank 1 sends `x[10]` and rank 3 receives `0 10 20 30 40 50 60 70 80 90` into `y[10]`.
- Both originals use `MPI_Ssend`, a synchronous send. It can finish once the matching receive has started.
- The lecture's `qsub job1.pbs` command is for a PBS cluster. On that cluster, follow its allocation instructions and name the hello executable `job1` if using the original script.

[SLIIT's starter repository](https://github.com/SLIIT-FacultyOfComputing/SE4060-MPI-Part1)

To submit, create an empty GitHub repository named `IT24101844`, or use your
existing student repository. For a new empty repository, run the commands below
in the extracted folder. Replace `YOUR_USERNAME` with your GitHub username.

```bash
git init -b main
git add .
git commit -m "Complete Lab 06 MPI exercises"
git remote add origin https://github.com/YOUR_USERNAME/IT24101844.git
git push -u origin main
```

For an existing repository, clone it, copy this folder into the clone, then use
`git add MPI_Lab_06`, `git commit` and `git push` from the clone. Use your own
GitHub account to authenticate. Build binaries are ignored by Git.

## Exercise 2 — Sum 1 to 10,000,000

```bash
mpirun -np 4 ./build/sum_mpi
```

Imagine summing 1 through 10 with three processes. Rank 0 adds 1–3 and gets 6.
Rank 1 adds 4–6 and gets 15. Rank 2 adds 7–10 and gets 34. Then
`MPI_Reduce(..., MPI_SUM, 0, MPI_COMM_WORLD)` sends the sum of those partial
totals to rank 0, so rank 0 gets 55.

The same calculation works when the workload does not divide evenly. Each rank
starts at `n * rank / size + 1` and stops before
`n * (rank + 1) / size + 1`. The program uses a 64-bit sum because the correct
answer, **50,000,005,000,000**, is larger than a 32-bit signed integer can hold.
The program uses a loop to do the assigned work and the formula
`n * (n + 1) / 2` to check the answer.

### Run on two actual nodes

If your course provides access to two Linux nodes using Open MPI over SSH,
make the executable available at the same absolute path on both nodes, with a
compatible MPI installation and SSH access from the launching node. Make a
file named `hosts.txt` containing the two actual hostnames in this format.

```text
node-a slots=2
node-b slots=2
```

Then launch from the directory containing `build/`.

```bash
mpirun --hostfile hosts.txt --map-by ppr:2:node -np 4 ./build/hello_mpi
mpirun --hostfile hosts.txt --map-by ppr:2:node -np 4 ./build/sum_mpi
```

Check for two different machine names in the hello output and the same sum as
your local run. If your cluster uses a scheduler, request two nodes and use
the launcher specified by the cluster. The included measurements are from
multiple ranks on one host.

## Exercise 3 — Estimate π with 10,000,000 Monte Carlo trials

```bash
mpirun -np 4 ./build/pi_mpi
```

Picture a square of side 1, with a quarter of a unit circle inside it. Generate
a random point `(x, y)` with both coordinates between 0 and 1. A point is
inside the quarter circle when `x*x + y*y <= 1`. The quarter circle has area
π/4, so the fraction of points inside estimates π/4.

```text
π estimate = 4 × (total hits / total trials)
```

If 79 of 100 points land inside, the estimate is `4 × 79/100 = 3.16`.
With four ranks, each checks 2,500,000 points. Each worker sends one integer
hit count with tag 42. Rank 0 adds those counts to its own. The seed is fixed,
and each rank starts at a different position in the same pseudorandom sequence
so that changing the rank count preserves the 10 million points.
The measured result was **7,853,925 hits, π ≈ 3.141570000**.

The old Dartmouth sample link in the lab handout returned HTTP 404. The
solution implements the quarter-circle method directly.

## Exercise 4 — Time and speedup graphs

The sheet lists Exercises 1 and 2. The benchmark includes the hello activity
submitted in Exercise 1, the sum in Exercise 2, and the π simulation in
Exercise 3. Reproduce the graphs from the project directory with this command.

```bash
python3 benchmark.py --ranks 1 2 4 8 --repeats 5
```

For Open MPI on a small local machine you can pass
`--launcher "mpirun --oversubscribe"` or use `--ranks 1 2 4`. To keep the
included sample graphs, choose a new directory using `--output my_results`.

- `results/timings.csv` contains all five repetitions and the median per rank count.
- `results/time_vs_processes.png` plots median time in milliseconds.
- `results/speedup_vs_processes.png` plots `T(1) / T(p)`, with a dashed
  line at ideal speedup `p`.

For example, the included sum median was 2.995 ms on one rank and 0.860 ms on
four ranks. The four-rank speedup was approximately `2.995 / 0.860 = 3.48×`.
Timing uses `MPI_Wtime` after a barrier and reports the slowest rank's interval.
The sum and π times include computation and result collection. The hello time
measures printing and flushing one line per rank, so it mostly reflects
printing overhead and scheduling. MPI launch time is outside these intervals.

## Exercise 5 — Mismatched message and buffered send

```bash
timeout -k 2s 5s mpirun -np 4 ./build/message_mismatch
mpirun -np 4 ./build/message2_bsend
```

In the mismatch, rank 1 sends to rank 3, and rank 3 waits for a send from
rank 2. Rank 2 never sends. The receive cannot match the message, so rank 3
stays blocked. Rank 1's synchronous send also stays blocked, and the job
hangs until the timeout ends it. GNU `timeout` returns 124 if the limit expires.

For the buffered version, rank 1 continues sending `x[10]` and rank 3
continues receiving into `y[10]`. The lab starter spells its file
`messaage2.cc`. The solution is named `message2.cc` and builds both versions.
Rank 1 allocates a separate MPI buffer sized using `MPI_Pack_size` plus
`MPI_BSEND_OVERHEAD`, attaches it, calls `MPI_Bsend(x, ...)`, and detaches
and frees the buffer. The numbers received remain `0 10 20 30 40 50 60 70 80 90`.

[Open MPI buffered send reference](https://docs.open-mpi.org/en/main/man-openmpi/man3/MPI_Bsend.3.html)

## Exercises 6 and 7 — Accept any sender, then use buffered send

```bash
mpirun -np 4 ./build/pi_mpi
mpirun -np 4 ./build/pi_any_source
mpirun -np 4 ./build/pi_bsend
```

Exercise 6 says “receiving Tag,” but `MPI_ANY_SOURCE` goes in the source
argument. Tag 42 still identifies the hit-count message. The original
receives in rank order, while the wildcard version can accept any worker
whose matching message is available.

```c
MPI_Recv(&worker_hits, 1, MPI_LONG_LONG_INT, MPI_ANY_SOURCE,
         HIT_TAG, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
```

In Exercise 7, each worker attaches a buffer and uses `MPI_Bsend` for its
local count. Rank 0 still uses `MPI_ANY_SOURCE`. All three versions produced
the same hit count and π estimate because they use the same sample points and
sum the same integer counts. Their execution times can differ. A single run
of each version is enough to check the counts, while a timing comparison
should use repeated measurements at the same rank count.

[Open MPI receive and wildcard reference](https://docs.open-mpi.org/en/main/man-openmpi/man3/MPI_Recv.3.html)

## Included run evidence

`results/verification.txt` contains terminal output captured on one host
with Open MPI 5.0.7. The runtime also reported container topology and UCX
diagnostics during these runs. The matching runs completed and the intentionally
mismatched run timed out. For a multi-node submission, use your cluster's
output as evidence.
