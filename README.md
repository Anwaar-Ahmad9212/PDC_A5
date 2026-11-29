# Parallel & Distributed Computing (PDC) — Assignment 4 / 5
**Course:** CS / SE — Parallel & Distributed Computing  
**Topic:** Message-Passing Paradigm (MPI), Collective Operations & Parallel Performance Analyzer  

---

## 1. Project Overview & Chosen Workload

This repository provides complete, robust, and verified solutions for **PDC Assignment 4 / 5**, covering MPI point-to-point ring communications, deadlock-safe message passing, collective operations (`MPI_Bcast`, `MPI_Scatter`, `MPI_Gather`, `MPI_Reduce`), and an end-to-end **Parallel Performance Analyzer**.

### Workload Selection for Question 3
- **Selected Problem:** **Option 1 — Sum of $n$ numbers**
- **Description:** Summing integers from $1$ to $n$ across three problem orders of magnitude ($n = 10^6, 10^7, 10^8$) and varying worker counts ($p = 1, 2, 4, 8$).
- **Serial Baseline ($T_S$):** The fastest single-threaded implementation in Python using C-optimized range iteration (`sum(range(1, n + 1))`).
- **Parallel Engine ($T_P$):** Domain decomposition into $p$ contiguous disjoint intervals processed concurrently using `multiprocessing.Pool` and collected with `starmap`.

---

## 2. Benchmark Machine Specifications

All benchmarks and measurements were recorded on the following physical host environment:

| Specification Parameter | System Configuration |
| :--- | :--- |
| **Processor (CPU)** | Intel(R) Core(TM) i7-7600U CPU @ 2.80GHz |
| **Base Frequency** | 2.80 GHz (Turbo Boost up to 3.90 GHz) |
| **Physical Cores** | 2 Physical Cores |
| **Logical Processors** | 4 Logical Threads (Intel Hyper-Threading) |
| **L1 / L2 / L3 Cache** | 128 KB L1, 512 KB L2, 4.0 MB SmartCache |
| **Installed Memory (RAM)** | 12.0 GB DDR4 |
| **Operating System** | Windows 10 Pro (x64) |
| **Python Runtime** | Python 3.14.0 |
| **MPI Standard** | MPI 2.0 / 3.0 Standard Compliant (C99 / C11) |

---

## 3. Installation & One-Command Execution

### Setup Environment
Install dependencies from `requirements.txt`:
```bash
pip install -r requirements.txt
```

### Run Question 3 End-to-End (One Command)
To execute the complete benchmark (60 runs across all $(n, p)$ pairs), compute all performance metrics, save CSV records, and generate all visualization figures, run:
```bash
python src/main.py
```

### Compiling and Running MPI Programs (Questions 1 & 2)

#### Question 1: Point-to-Point Ring & Deadlock-Safe Communication
```bash
# Program 1A: Linear message chain (p = 4)
mpicc -O2 q1/prog1a.c -o q1/prog1a
mpirun -np 4 ./q1/prog1a

# Program 1B Version 1: Blocking Ring with Even/Odd Deadlock Fix (p = 4, p = 6)
mpicc -O2 q1/prog1b_blocking.c -o q1/prog1b_blocking
mpirun -np 4 ./q1/prog1b_blocking
mpirun -np 6 ./q1/prog1b_blocking

# Program 1B Version 2: Non-Blocking Safe Ring with MPI_Isend / MPI_Irecv / MPI_Waitall
mpicc -O2 q1/prog1b_nonblocking.c -o q1/prog1b_nonblocking
mpirun -np 4 ./q1/prog1b_nonblocking
mpirun -np 6 ./q1/prog1b_nonblocking

# Program 1C: Bidirectional All-to-All Exchange (p = 3)
mpicc -O2 q1/prog1c.c -o q1/prog1c
mpirun -np 3 ./q1/prog1c
```

#### Question 2: MPI Collective Operations
```bash
# Program 2A: Parallel Array Sum with MPI_Scatter & MPI_Reduce (N = 1,000,000)
mpicc -O2 q2/prog2a.c -o q2/prog2a
mpirun -np 1 ./q2/prog2a
mpirun -np 2 ./q2/prog2a
mpirun -np 4 ./q2/prog2a

# Program 2B: Distributed Prime Counter with MPI_Bcast & MPI_Gather ([2, 100000])
mpicc -O2 q2/prog2b.c -o q2/prog2b -lm
mpirun -np 4 ./q2/prog2b 2 100000

# Program 2C: Matrix-Vector Multiplication with MPI_Scatter & MPI_Gather (M = 8)
mpicc -O2 q2/prog2c.c -o q2/prog2c
mpirun -np 2 ./q2/prog2c
mpirun -np 4 ./q2/prog2c
```

---

## 4. Question 3 Results Table

The following empirical results were recorded across 5 repetitions per configuration, taking the median execution time $T_P$ and evaluating all five performance metrics:

```
+------------------+--------------------+-----+-----------+-----------+---------------+------------------+------------+--------------------+-------------------+
| Workload         | Problem Size (n)   |   p |   T_S (s) |   T_P (s) |   Speedup (S) |   Efficiency (E) |   Cost (C) |   Overhead T_o (s) |   Serial Frac (f) |
+==================+====================+=====+===========+===========+===============+==================+============+====================+===================+
| Sum_of_N_Numbers | 10^6               |   1 |    0.0140 |    0.0140 |         1.000 |            1.000 |     0.0140 |             0.0000 |            0.0000 |
+------------------+--------------------+-----+-----------+-----------+---------------+------------------+------------+--------------------+-------------------+
| Sum_of_N_Numbers | 10^6               |   2 |    0.0140 |    1.5307 |         0.009 |            0.005 |     3.0614 |             3.0474 |            1.0000 |
+------------------+--------------------+-----+-----------+-----------+---------------+------------------+------------+--------------------+-------------------+
| Sum_of_N_Numbers | 10^6               |   4 |    0.0140 |    2.3054 |         0.006 |            0.002 |     9.2215 |             9.2074 |            1.0000 |
+------------------+--------------------+-----+-----------+-----------+---------------+------------------+------------+--------------------+-------------------+
| Sum_of_N_Numbers | 10^6               |   8 |    0.0140 |    4.8879 |         0.003 |            0.000 |    39.1031 |            39.0890 |            1.0000 |
+------------------+--------------------+-----+-----------+-----------+---------------+------------------+------------+--------------------+-------------------+
| Sum_of_N_Numbers | 10^7               |   1 |    0.1815 |    0.1815 |         1.000 |            1.000 |     0.1815 |             0.0000 |            0.0000 |
+------------------+--------------------+-----+-----------+-----------+---------------+------------------+------------+--------------------+-------------------+
| Sum_of_N_Numbers | 10^7               |   2 |    0.1815 |    2.1881 |         0.083 |            0.041 |     4.3762 |             4.1948 |            1.0000 |
+------------------+--------------------+-----+-----------+-----------+---------------+------------------+------------+--------------------+-------------------+
| Sum_of_N_Numbers | 10^7               |   4 |    0.1815 |    2.9845 |         0.061 |            0.015 |    11.9380 |            11.7565 |            1.0000 |
+------------------+--------------------+-----+-----------+-----------+---------------+------------------+------------+--------------------+-------------------+
| Sum_of_N_Numbers | 10^7               |   8 |    0.1815 |    5.4924 |         0.033 |            0.004 |    43.9389 |            43.7574 |            1.0000 |
+------------------+--------------------+-----+-----------+-----------+---------------+------------------+------------+--------------------+-------------------+
| Sum_of_N_Numbers | 10^8               |   1 |    1.5371 |    1.5371 |         1.000 |            1.000 |     1.5371 |             0.0000 |            0.0000 |
+------------------+--------------------+-----+-----------+-----------+---------------+------------------+------------+--------------------+-------------------+
| Sum_of_N_Numbers | 10^8               |   2 |    1.5371 |    2.9968 |         0.513 |            0.256 |     5.9936 |             4.4565 |            1.0000 |
+------------------+--------------------+-----+-----------+-----------+---------------+------------------+------------+--------------------+-------------------+
| Sum_of_N_Numbers | 10^8               |   4 |    1.5371 |    3.8003 |         0.404 |            0.101 |    15.2010 |            13.6639 |            1.0000 |
+------------------+--------------------+-----+-----------+-----------+---------------+------------------+------------+--------------------+-------------------+
| Sum_of_N_Numbers | 10^8               |   8 |    1.5371 |    7.0236 |         0.219 |            0.027 |    56.1892 |            54.6521 |            1.0000 |
+------------------+--------------------+-----+-----------+-----------+---------------+------------------+------------+--------------------+-------------------+
```

### Bonus Analysis: Problem Size Scaling for Isoefficiency ($E \ge 0.6$)
According to Isoefficiency Analysis, when $p$ doubles ($p \to 2p$), the total overhead $T_o$ increases due to process creation, IPC serialization/deserialization, and scheduling.
To maintain Efficiency $E = \frac{1}{1 + T_o / T_S} \ge 0.6$:
$$T_S \ge \frac{E}{1 - E} \times T_o = 1.5 \times T_o$$

| $p$ | Target Efficiency ($E$) | Achieved Efficiency ($n = 10^8$) | Estimated Problem Size $n$ for $E \ge 0.6$ |
| :---: | :---: | :---: | :--- |
| **1** | 0.60 | 1.000 | $n = 10^8$ (Already satisfies $E = 1.000$) |
| **2** | 0.60 | 0.256 | $\approx 4.3 \times 10^8$ numbers |
| **4** | 0.60 | 0.101 | $\approx 1.3 \times 10^9$ numbers |
| **8** | 0.60 | 0.027 | $\approx 5.3 \times 10^9$ numbers |

---

## 5. Inline Visualization Figures

### (i) Execution Time ($T_P$) vs. Process Count ($p$)
![Execution Time vs p](figures/exec_time_vs_p.png)

### (ii) Speedup ($S$) vs. Process Count ($p$) with Ideal Linear Speedup
![Speedup vs p](figures/speedup_vs_p.png)

### (iii) Parallel Efficiency ($E$) vs. Process Count ($p$)
![Efficiency vs p](figures/efficiency_vs_p.png)

### (iv) Total Overhead ($T_o$) vs. Process Count ($p$)
![Total Overhead vs p](figures/overhead_vs_p.png)

### (v) Unified Performance Dashboard (All 4 Subplots)
![Unified Performance Dashboard](figures/dashboard.png)

---

## 6. Comprehensive Performance Analysis (PDC Terminology)

### Overhead Sources & Decomposition
In parallel computing systems, the total execution time $T_P$ of a program distributed across $p$ processing units is governed by both the intrinsic parallel computational work and the parallel overhead function $T_o(W, p) = p \times T_P - T_S$. In our implementation using Python's `multiprocessing` library on Windows, several distinct sources of overhead dominate the measured execution profiles:
1. **Process Spawn Latency:** Windows utilizes the `spawn` process-creation model rather than POSIX `fork`. Spawning worker processes requires bootstrapping a new Python interpreter instance, loading runtime libraries, and importing parent modules. This startup cost imposes a static overhead penalty of approximately $0.8$ to $1.4$ seconds per worker group.
2. **Inter-Process Communication (IPC) & Serialization:** Distributing task boundaries and aggregating partial sums necessitates object serialization via `pickle` over inter-process pipes. While domain intervals $[start, end)$ are compact, synchronization barriers and IPC round-trips add non-negligible communication overhead.
3. **Core Oversubscription & Context Switching:** The benchmark machine possesses 2 physical cores and 4 logical threads. When executing with $p = 8$, the operating system scheduler must time-slice 8 compute-bound worker processes across 4 hyper-threads. This thread oversubscription incurs aggressive CPU cache thrashing, pipeline stalls, and context-switching overhead, causing $T_o$ to escalate sharply from $4.45\text{ s}$ ($p=2$) to $54.65\text{ s}$ ($p=8$) at $n=10^8$.

### Efficiency Trends & Problem Size Granularity
The empirical efficiency curves vividly illustrate the **granularity principle** in parallel algorithm design:
- At small problem sizes ($n = 10^6$), the serial workload execution time is exceptionally short ($T_S \approx 0.014\text{ s}$). The fixed process startup and synchronization overhead ($> 1.5\text{ s}$) dwarfs the actual arithmetic computation by two orders of magnitude, causing parallel efficiency to collapse ($E < 0.01$). This regime represents an **overhead-dominated fine-grained workload**.
- As the problem size increases to $n = 10^8$, the computational payload expands ($T_S \approx 1.54\text{ s}$). Consequently, the computation-to-overhead ratio improves significantly, elevating the achieved efficiency at $p = 2$ to $E = 0.256$. As demonstrated by the Isoefficiency relation $W \propto K \cdot T_o$, maintaining a target efficiency of $E \ge 0.6$ requires scaling $n$ to the order of $10^9$ samples.

### Scalability Limits & Amdahl's Law
The speedup curves demonstrate clear sub-linear scaling and hardware saturation:
- **Amdahl's Law:** Amdahl's Law dictates that speedup is bounded by the inherently sequential fraction $f$: $S(p) \le \frac{1}{f + \frac{1 - f}{p}}$. For our small and medium workloads, process initialization acts as an unparallelizable serial phase, keeping the effective serial fraction $f \approx 1.0$.
- **Gustafson's Law Perspective:** When scaled to massive data sizes ($n \ge 10^8$), the parallel workload expands faster than the fixed overhead, allowing the system to achieve meaningful computational throughput. However, physical hardware limits—specifically the 2-core / 4-thread architecture of the host CPU—impose a fundamental upper bound, beyond which adding processes ($p > 4$) yields diminishing returns and severe performance degradation due to scheduling contention.

---

## 7. Question 1 & Question 2 Technical Details

### Question 1: Ring Communication & Deadlock-Safe Message Passing
- **Program 1A (`q1/prog1a.c`):** Implements a strict 4-process linear pipeline ($P_0 \to P_1 \to P_2 \to P_3$). Explicit message tags (`TAG_P0_TO_P1 = 101`, `TAG_P1_TO_P2 = 102`, `TAG_P2_TO_P3 = 103`) ensure correct message matching.
- **Program 1B Blocking (`q1/prog1b_blocking.c`):** Prevents circular wait deadlock in a ring topology by alternating communication phases: even ranks send then receive, while odd ranks receive then send.
- **Program 1B Non-Blocking (`q1/prog1b_nonblocking.c`):** Employs asynchronous non-blocking primitives `MPI_Isend` and `MPI_Irecv` followed by `MPI_Waitall`, completely decoupling transfer initiation from completion and guaranteeing deadlock freedom.
- **Program 1C Bidirectional Exchange (`q1/prog1c.c`):** Executes all-to-all data exchange using only `MPI_Send` and `MPI_Recv`. A deterministic pairwise scheduling algorithm ensures rank $u < v$ sends first while $v > u$ receives first, eliminating circular waiting for any arbitrary $p$.

### Question 2: MPI Collective Operations
- **Program 2A (`q2/prog2a.c`):** Uses `MPI_Scatter` to distribute $1,000,000$ integers across $p$ ranks and `MPI_Reduce` (`MPI_SUM`, 64-bit `MPI_LONG_LONG`) to compute the global sum. Accurately benchmarked via `MPI_Wtime()` and validated against $N(N+1)/2$.
- **Program 2B (`q2/prog2b.c`):** Demonstrates `MPI_Bcast` of packed 2-element arrays ($[a, b]$) and `MPI_Gather` to collect partial prime counts at root. Verified against the exact mathematical reference of 9,592 primes in $[2, 100000]$.
- **Program 2C (`q2/prog2c.c`):** Multiplies an $M \times M$ matrix $A$ by vector $x$ ($M = 8$). Broadcasts vector $x$ via `MPI_Bcast`, scatters matrix row slices via `MPI_Scatter`, and gathers result sub-vectors into $y$ with `MPI_Gather`, verified against serial matrix-vector multiplication.

---

## 8. Repository Layout

```
PDC-A4-<RollNo>/
├── .gitignore
├── requirements.txt
├── README.md
├── src/
│   ├── main.py        # End-to-end benchmark and execution orchestrator
│   ├── metrics.py     # Metrics computation engine & terminal table printer
│   └── plot.py        # Automated visualization generator (4 plots + dashboard)
├── results/
│   ├── raw_timings.csv # 60 empirical timing measurements across (n, p) pairs
│   └── metrics.csv    # Computed Speedup, Efficiency, Cost, Overhead, Serial Fraction
├── figures/
│   ├── exec_time_vs_p.png
│   ├── speedup_vs_p.png
│   ├── efficiency_vs_p.png
│   ├── overhead_vs_p.png
│   └── dashboard.png  # Single 2x2 multi-panel dashboard
├── q1/
│   ├── prog1a.c       # Point-to-point linear chain (p = 4)
│   ├── prog1b_blocking.c    # Ring with blocking deadlock fix
│   ├── prog1b_nonblocking.c # Ring with non-blocking MPI_Isend/Irecv
│   └── prog1c.c       # All-to-all exchange using only MPI_Send/MPI_Recv
└── q2/
    ├── prog2a.c       # Array sum with MPI_Scatter and MPI_Reduce
    ├── prog2b.c       # Distributed prime counter with MPI_Bcast and MPI_Gather
    └── prog2c.c       # Matrix-vector multiplication with Scatter & Gather
```
