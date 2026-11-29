"""
Question 3 - Part B: Metrics Engine
Computes parallel performance metrics from raw_timings.csv:
  - Speedup: S = T_S / T_P
  - Efficiency: E = S / p
  - Cost: C = p * T_P
  - Total Overhead: T_o = p * T_P - T_S
  - Serial Fraction (Amdahl): f = (1/S - 1/p) / (1 - 1/p)

Outputs results to results/metrics.csv and prints formatted terminal table.
Includes Bonus: Problem size estimation to maintain E >= 0.6 as p doubles.
"""

import os
import pandas as pd
import numpy as np


def compute_speedup(t_s: float, t_p: float) -> float:
    """Speedup S = T_S / T_P"""
    return t_s / t_p if t_p > 0 else 0.0


def compute_efficiency(speedup: float, p: int) -> float:
    """Efficiency E = S / p"""
    return speedup / p if p > 0 else 0.0


def compute_cost(p: int, t_p: float) -> float:
    """Cost C = p * T_P"""
    return p * t_p


def compute_overhead(p: int, t_p: float, t_s: float) -> float:
    """Total Overhead T_o = p * T_P - T_S"""
    return p * t_p - t_s


def compute_serial_fraction(speedup: float, p: int) -> float:
    """
    Serial Fraction (Amdahl's Law):
      f = (1/S - 1/p) / (1 - 1/p)
    For p = 1, Amdahl's formula has 0/0; by definition f = 1.0 (or 0 overhead).
    """
    if p <= 1:
        return 0.0
    denom = 1.0 - (1.0 / p)
    numer = (1.0 / speedup) - (1.0 / p)
    f = numer / denom
    # Bound within valid physical range [0.0, 1.0]
    return max(0.0, min(1.0, f))


def estimate_problem_size_for_efficiency(metrics_df: pd.DataFrame, target_e: float = 0.6) -> str:
    """
    Bonus: Estimate the problem size needed to maintain E >= 0.6 as p doubles.
    Uses isoefficiency relation: W = K * T_o(W, p).
    """
    report = []
    report.append(f"\n{'='*75}")
    report.append(f"BONUS ANALYSIS: Problem Size Scaling to Maintain Efficiency E >= {target_e}")
    report.append(f"{'='*75}")
    report.append(
        "According to Isoefficiency Analysis, when p doubles (p -> 2p), the total parallel\n"
        "overhead T_o increases due to process creation, IPC coordination, and scheduling.\n"
        f"To keep Efficiency E = 1 / (1 + T_o / T_S) >= {target_e}:\n"
        f"  Requirement: T_S >= ({target_e} / (1 - {target_e})) * T_o = 1.5 * T_o\n"
    )

    p_values = sorted(metrics_df['p'].unique())
    n_values = sorted(metrics_df['n'].unique())

    report.append(f"{'p':<6} | {'Target E':<10} | {'Achieved E (at n=10^8)':<24} | {'Estimated n for E >= 0.6':<30}")
    report.append("-" * 75)

    for p in p_values:
        sub = metrics_df[metrics_df['p'] == p]
        max_n_row = sub[sub['n'] == max(n_values)].iloc[0]
        achieved_e = max_n_row['efficiency']

        if achieved_e >= target_e:
            est_n = f"n = {int(max_n_row['n']):,d} (Already meets E={achieved_e:.3f})"
        else:
            # Need to scale n proportional to overhead
            scaling_factor = (target_e / (1 - target_e)) * (max_n_row['overhead_sec'] / max_n_row['t_s_sec'])
            estimated_n = max(max_n_row['n'] * scaling_factor, max_n_row['n'] * 2)
            est_n = f"~ {estimated_n:.1e} samples"

        report.append(f"{p:<6} | {target_e:<10.1f} | {achieved_e:<24.3f} | {est_n:<30}")

    report.append("=" * 75)
    return "\n".join(report)


def calculate_and_save_metrics(raw_csv_path: str = "results/raw_timings.csv",
                               output_csv_path: str = "results/metrics.csv") -> pd.DataFrame:
    """Reads raw_timings.csv, aggregates by median, calculates metrics, saves to metrics.csv."""
    if not os.path.exists(raw_csv_path):
        raise FileNotFoundError(f"Raw timings file not found: {raw_csv_path}")

    raw_df = pd.read_csv(raw_csv_path)

    # Calculate median execution time T_P for each (workload, n, p)
    grouped = raw_df.groupby(['workload', 'n', 'p'])['time_sec'].median().reset_index()
    grouped.rename(columns={'time_sec': 't_p_sec'}, inplace=True)

    # Determine T_S for each problem size n (serial baseline: median time at p=1)
    serial_baseline = grouped[grouped['p'] == 1][['n', 't_p_sec']].rename(columns={'t_p_sec': 't_s_sec'})
    metrics_df = pd.merge(grouped, serial_baseline, on='n', how='left')

    # Compute all 5 metrics
    metrics_df['speedup'] = metrics_df.apply(lambda r: compute_speedup(r['t_s_sec'], r['t_p_sec']), axis=1)
    metrics_df['efficiency'] = metrics_df.apply(lambda r: compute_efficiency(r['speedup'], int(r['p'])), axis=1)
    metrics_df['cost'] = metrics_df.apply(lambda r: compute_cost(int(r['p']), r['t_p_sec']), axis=1)
    metrics_df['overhead_sec'] = metrics_df.apply(lambda r: compute_overhead(int(r['p']), r['t_p_sec'], r['t_s_sec']), axis=1)
    metrics_df['serial_fraction'] = metrics_df.apply(lambda r: compute_serial_fraction(r['speedup'], int(r['p'])), axis=1)

    # Ensure results directory exists and save metrics.csv
    os.makedirs(os.path.dirname(output_csv_path), exist_ok=True)
    metrics_df.to_csv(output_csv_path, index=False)
    print(f"[Metrics Engine] Successfully calculated and saved metrics to: {output_csv_path}")

    # Print formatted terminal table
    display_df = metrics_df.copy()
    display_df['n_label'] = display_df['n'].apply(lambda val: f"10^{int(np.log10(val))}")
    display_df['t_s_sec'] = display_df['t_s_sec'].apply(lambda x: f"{x:.4f}")
    display_df['t_p_sec'] = display_df['t_p_sec'].apply(lambda x: f"{x:.4f}")
    display_df['speedup'] = display_df['speedup'].apply(lambda x: f"{x:.3f}")
    display_df['efficiency'] = display_df['efficiency'].apply(lambda x: f"{x:.3f}")
    display_df['cost'] = display_df['cost'].apply(lambda x: f"{x:.4f}")
    display_df['overhead_sec'] = display_df['overhead_sec'].apply(lambda x: f"{x:.4f}")
    display_df['serial_fraction'] = display_df['serial_fraction'].apply(lambda x: f"{x:.4f}")

    table_cols = ['workload', 'n_label', 'p', 't_s_sec', 't_p_sec', 'speedup', 'efficiency', 'cost', 'overhead_sec', 'serial_fraction']
    headers = ['Workload', 'Problem Size (n)', 'p', 'T_S (s)', 'T_P (s)', 'Speedup (S)', 'Efficiency (E)', 'Cost (C)', 'Overhead T_o (s)', 'Serial Frac (f)']

    print("\n" + "=" * 105)
    print("PARALLEL PERFORMANCE METRICS SUMMARY TABLE")
    print("=" * 105)
    try:
        from tabulate import tabulate
        print(tabulate(display_df[table_cols], headers=headers, tablefmt='grid', showindex=False))
    except ImportError:
        header_str = " | ".join(f"{h:<12}" for h in headers)
        print(header_str)
        print("-" * len(header_str))
        for _, row in display_df[table_cols].iterrows():
            print(" | ".join(f"{str(val):<12}" for val in row))
    print("=" * 105)

    # Print Bonus Estimation
    bonus_text = estimate_problem_size_for_efficiency(metrics_df, target_e=0.6)
    print(bonus_text)

    return metrics_df


if __name__ == "__main__":
    calculate_and_save_metrics()
