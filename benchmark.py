"""Measure the MPI exercises and generate two plots from median times."""

import argparse
import csv
from pathlib import Path
import re
import shlex
from statistics import median
import subprocess

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

PROGRAMS = {
    "hello_mpi": "Hello MPI (Ex. 1)",
    "sum_mpi": "Sum (Ex. 2)",
    "pi_mpi": "Monte Carlo π (Ex. 3)",
}


def elapsed_seconds(launcher, program, ranks):
    output = subprocess.check_output(
        [*launcher, "-np", str(ranks), f"./build/{program}"],
        text=True,
        timeout=60,
    )
    return float(re.search(r"time_seconds=(\d+\.\d+)", output)[1])


def plot(rows, field, title, ylabel, destination):
    figure, axes = plt.subplots(1, 3, figsize=(12, 3.6), layout="constrained")
    figure.suptitle(title, fontsize=16, fontweight="bold")
    for axis, (program, label) in zip(axes, PROGRAMS.items()):
        points = [row for row in rows if row["program"] == program]
        ranks = [row["ranks"] for row in points]
        axis.plot(ranks, [row[field] for row in points], "o-", color="#086788")
        if field == "speedup":
            axis.plot(ranks, ranks, "--", color="#747a81", label="Ideal")
            axis.legend(frameon=False)
        axis.set(title=label, xlabel="MPI processes (ranks)", xticks=ranks)
        axis.set_ylabel(ylabel)
        axis.grid(axis="y", alpha=0.25)
    figure.savefig(destination, dpi=180)
    plt.close(figure)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--launcher", default="mpirun", help="MPI command and flags")
    parser.add_argument("--ranks", type=int, nargs="+", default=[1, 2, 4, 8])
    parser.add_argument("--repeats", type=int, default=5)
    parser.add_argument("--output", type=Path, default=Path("results"))
    args = parser.parse_args()
    if 1 not in args.ranks or min(args.ranks) < 1 or args.repeats < 1:
        parser.error("Include 1 in the positive rank counts and use at least one repeat.")

    launcher = shlex.split(args.launcher)
    rows = []
    for program in PROGRAMS:
        for ranks in sorted(set(args.ranks)):
            times = [elapsed_seconds(launcher, program, ranks)
                     for _ in range(args.repeats)]
            seconds = median(times)
            if ranks == 1:
                baseline = seconds
            rows.append({
                "program": program,
                "ranks": ranks,
                "median_seconds": seconds,
                "milliseconds": seconds * 1000,
                "speedup": baseline / seconds,
                "individual_seconds": " ".join(f"{value:.9f}" for value in times),
            })

    args.output.mkdir(parents=True, exist_ok=True)
    with (args.output / "timings.csv").open("w", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
    plot(rows, "milliseconds", "Execution time vs. MPI processes",
         "Median time (ms)", args.output / "time_vs_processes.png")
    plot(rows, "speedup", "Speedup vs. MPI processes",
         "Speedup (T₁ / Tₚ)", args.output / "speedup_vs_processes.png")


if __name__ == "__main__":
    main()
