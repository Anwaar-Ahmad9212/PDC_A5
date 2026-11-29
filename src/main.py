"""
Question 3 - Part A: Serial vs. Parallel Implementation & End-to-End Runner
Workload Option: Option 1 - Sum of n numbers

Runs serial and parallel implementations for:
  p in [1, 2, 4, 8]
  n in [10^6, 10^7, 10^8]
  Repeated 5 times per configuration.

Records all measurements to results/raw_timings.csv.
Then automatically invokes metrics.py and plot.py for complete end-to-end execution.
Command: python src/main.py
"""

import os
import sys
import time
import csv
import multiprocessing as mp
from typing import List, Tuple

# Import sibling modules
from metrics import calculate_and_save_metrics
from plot import generate_all_plots


def serial_sum(n: int) -> int:
    """
    Fastest single-threaded implementation of summing numbers 1..n in Python.
    Uses Python's built-in sum() over a range generator which executes at C-speed.
    """
    return sum(range(1, n + 1))


def chunk_worker(start: int, end: int) -> int:
    """
    Worker function executed by each child process in the process pool.
    Computes sum of half-open interval [start, end).
    """
    return sum(range(start, end))


def parallel_sum(n: int, p: int) -> int:
    """
    Parallel implementation using Python multiprocessing.
    Divides domain [1, n] into p disjoint chunks and computes partial sums concurrently.
    """
    chunk_size = n // p
    chunks: List[Tuple[int, int]] = []
    
    for i in range(p):
        start = i * chunk_size + 1
        end = (i + 1) * chunk_size + 1 if i < p - 1 else n + 1
        chunks.append((start, end))

    with mp.Pool(processes=p) as pool:
        partial_sums = pool.starmap(chunk_worker, chunks)

    return sum(partial_sums)


def run_benchmark():
    """
    Executes the comprehensive timing matrix:
      p in [1, 2, 4, 8]
      n in [10^6, 10^7, 10^8]
      5 repetitions per (n, p) configuration.
    Saves measurements to results/raw_timings.csv.
    """
    workload_name = "Sum_of_N_Numbers"
    problem_sizes = [10**6, 10**7, 10**8]
    process_counts = [1, 2, 4, 8]
    repeats = 5

    results_dir = "results"
    os.makedirs(results_dir, exist_ok=True)
    raw_csv_path = os.path.join(results_dir, "raw_timings.csv")

    print("=" * 75)
    print("PARALLEL PERFORMANCE ANALYZER: BENCHMARK EXECUTION")
    print("=" * 75)
    print(f"Workload       : {workload_name} (Option 1)")
    print(f"Problem sizes  : {problem_sizes} (10^6, 10^7, 10^8)")
    print(f"Process counts : {process_counts}")
    print(f"Repetitions    : {repeats} runs per configuration")
    print(f"Output File    : {raw_csv_path}")
    print("=" * 75)

    records = []

    # Verification run to verify serial and parallel return identical correct arithmetic sums
    test_n = 1000
    expected_sum = (test_n * (test_n + 1)) // 2
    assert serial_sum(test_n) == expected_sum, "Serial sum verification failed!"
    assert parallel_sum(test_n, p=4) == expected_sum, "Parallel sum verification failed!"
    print("[Verification] Mathematical verification confirmed: serial & parallel outputs match N*(N+1)/2.\n")

    for n in problem_sizes:
        print(f">>> Running Benchmark for Problem Size n = 10^{int(len(str(n))-1)} ({n:,d})")
        for p in process_counts:
            times = []
            for run_idx in range(1, repeats + 1):
                t_start = time.perf_counter()
                if p == 1:
                    # When p=1, measure fastest single-threaded baseline
                    _ = serial_sum(n)
                else:
                    _ = parallel_sum(n, p)
                t_end = time.perf_counter()
                elapsed = t_end - t_start
                times.append(elapsed)

                records.append({
                    'workload': workload_name,
                    'n': n,
                    'p': p,
                    'run': run_idx,
                    'time_sec': elapsed
                })
                print(f"    [p={p} | Run {run_idx}/{repeats}] Time: {elapsed:.5f} s")

            median_time = sorted(times)[len(times) // 2]
            print(f"    --> p={p} Median Time: {median_time:.5f} s\n")

    # Save all raw timings to CSV
    fieldnames = ['workload', 'n', 'p', 'run', 'time_sec']
    with open(raw_csv_path, mode='w', newline='') as f:
        writer = csv.DictWriter(f, fieldnames=fieldnames)
        writer.writeheader()
        writer.writerows(records)

    print(f"[Success] All {len(records)} measurements successfully saved to {raw_csv_path}!\n")


def main():
    """End-to-end orchestrator: runs benchmarks, metrics engine, and plot generator."""
    # Step 1: Benchmark timing execution
    run_benchmark()

    # Step 2: Compute performance metrics & display table
    print("\n>>> Launching Metrics Engine (src/metrics.py)...")
    calculate_and_save_metrics()

    # Step 3: Generate visual plots & dashboard
    print("\n>>> Launching Automated Visualization Engine (src/plot.py)...")
    generate_all_plots()

    print("\n" + "=" * 75)
    print("ALL PIPELINE STAGES COMPLETED SUCCESSFULLY!")
    print("  1. Raw Timings  : results/raw_timings.csv")
    print("  2. Metrics CSV  : results/metrics.csv")
    print("  3. Figures      : figures/ (4 plots + 1 unified dashboard)")
    print("=" * 75)


if __name__ == "__main__":
    # Required for Windows multiprocessing spawn safety
    mp.freeze_support()
    main()
