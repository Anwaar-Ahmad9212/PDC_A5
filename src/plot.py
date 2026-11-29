"""
Question 3 - Part C: Automated Visualization
Reads results/metrics.csv and automatically generates publication-quality plots:
  i.   Execution time vs. p - one line per problem size n
  ii.  Speedup vs. p - includes ideal linear speedup dashed line (S = p)
  iii. Efficiency vs. p - one line per problem size n
  iv.  Total overhead T_o vs. p
  v.   A single dashboard figure with all 4 plots as subplots

All figures saved to figures/ with clear titles, labelled axes (with units), and legends.
"""

import os
import pandas as pd
import numpy as np
import matplotlib.pyplot as plt


def set_plotting_style():
    """Sets a clean, professional aesthetic for all figures."""
    plt.style.use('seaborn-v0_8-whitegrid' if 'seaborn-v0_8-whitegrid' in plt.style.available else 'default')
    plt.rcParams.update({
        'font.size': 11,
        'axes.labelsize': 12,
        'axes.titlesize': 13,
        'xtick.labelsize': 10,
        'ytick.labelsize': 10,
        'legend.fontsize': 10,
        'figure.titlesize': 14,
        'lines.linewidth': 2.2,
        'lines.markersize': 7,
    })


def generate_all_plots(metrics_csv_path: str = "results/metrics.csv",
                       output_dir: str = "figures/"):
    """Generates the four individual plots and the unified dashboard."""
    if not os.path.exists(metrics_csv_path):
        raise FileNotFoundError(f"Metrics CSV file not found: {metrics_csv_path}")

    os.makedirs(output_dir, exist_ok=True)
    df = pd.read_csv(metrics_csv_path)

    set_plotting_style()

    n_values = sorted(df['n'].unique())
    p_values = sorted(df['p'].unique())
    colors = ['#1f77b4', '#2ca02c', '#d62728', '#9467bd']
    markers = ['o', 's', '^', 'D']

    # Helper function to get clean formatted label for n
    def format_n(n_val):
        exp = int(np.log10(n_val))
        return f"$n = 10^{exp}$"

    # =========================================================================
    # Plot 1: Execution Time vs. p
    # =========================================================================
    fig, ax = plt.subplots(figsize=(7, 5))
    for idx, n in enumerate(n_values):
        sub = df[df['n'] == n].sort_values('p')
        ax.plot(sub['p'], sub['t_p_sec'], marker=markers[idx], color=colors[idx], label=format_n(n))

    ax.set_title("Execution Time ($T_P$) vs. Number of Processes ($p$)", fontweight='bold')
    ax.set_xlabel("Number of Processes ($p$)")
    ax.set_ylabel("Execution Time (Seconds)")
    ax.set_xticks(p_values)
    ax.set_yscale('log')
    ax.grid(True, which="both", ls="--", alpha=0.5)
    ax.legend(title="Problem Size", loc='upper right')
    fig.tight_layout()
    plot1_path = os.path.join(output_dir, "exec_time_vs_p.png")
    fig.savefig(plot1_path, dpi=300)
    plt.close(fig)
    print(f"[Plot Engine] Saved: {plot1_path}")

    # =========================================================================
    # Plot 2: Speedup vs. p (with ideal linear speedup line)
    # =========================================================================
    fig, ax = plt.subplots(figsize=(7, 5))
    # Ideal linear speedup dashed line
    ax.plot(p_values, p_values, 'k--', label="Ideal Linear Speedup ($S = p$)", alpha=0.8)

    for idx, n in enumerate(n_values):
        sub = df[df['n'] == n].sort_values('p')
        ax.plot(sub['p'], sub['speedup'], marker=markers[idx], color=colors[idx], label=format_n(n))

    ax.set_title("Speedup ($S$) vs. Number of Processes ($p$)", fontweight='bold')
    ax.set_xlabel("Number of Processes ($p$)")
    ax.set_ylabel("Speedup ($S = T_S / T_P$)")
    ax.set_xticks(p_values)
    ax.grid(True, ls="--", alpha=0.5)
    ax.legend(title="Problem Size", loc='upper left')
    fig.tight_layout()
    plot2_path = os.path.join(output_dir, "speedup_vs_p.png")
    fig.savefig(plot2_path, dpi=300)
    plt.close(fig)
    print(f"[Plot Engine] Saved: {plot2_path}")

    # =========================================================================
    # Plot 3: Efficiency vs. p
    # =========================================================================
    fig, ax = plt.subplots(figsize=(7, 5))
    ax.axhline(1.0, color='gray', linestyle=':', label="Ideal Efficiency ($E = 1.0$)", alpha=0.7)
    ax.axhline(0.6, color='orange', linestyle='--', label="Target Threshold ($E = 0.6$)", alpha=0.7)

    for idx, n in enumerate(n_values):
        sub = df[df['n'] == n].sort_values('p')
        ax.plot(sub['p'], sub['efficiency'], marker=markers[idx], color=colors[idx], label=format_n(n))

    ax.set_title("Parallel Efficiency ($E$) vs. Number of Processes ($p$)", fontweight='bold')
    ax.set_xlabel("Number of Processes ($p$)")
    ax.set_ylabel("Efficiency ($E = S / p$)")
    ax.set_xticks(p_values)
    ax.set_ylim(0.0, 1.15)
    ax.grid(True, ls="--", alpha=0.5)
    ax.legend(title="Problem Size", loc='lower left')
    fig.tight_layout()
    plot3_path = os.path.join(output_dir, "efficiency_vs_p.png")
    fig.savefig(plot3_path, dpi=300)
    plt.close(fig)
    print(f"[Plot Engine] Saved: {plot3_path}")

    # =========================================================================
    # Plot 4: Total Overhead T_o vs. p
    # =========================================================================
    fig, ax = plt.subplots(figsize=(7, 5))
    for idx, n in enumerate(n_values):
        sub = df[df['n'] == n].sort_values('p')
        ax.plot(sub['p'], sub['overhead_sec'], marker=markers[idx], color=colors[idx], label=format_n(n))

    ax.set_title("Total Overhead ($T_o$) vs. Number of Processes ($p$)", fontweight='bold')
    ax.set_xlabel("Number of Processes ($p$)")
    ax.set_ylabel("Total Overhead $T_o = p \\times T_P - T_S$ (Seconds)")
    ax.set_xticks(p_values)
    ax.grid(True, ls="--", alpha=0.5)
    ax.legend(title="Problem Size", loc='upper left')
    fig.tight_layout()
    plot4_path = os.path.join(output_dir, "overhead_vs_p.png")
    fig.savefig(plot4_path, dpi=300)
    plt.close(fig)
    print(f"[Plot Engine] Saved: {plot4_path}")

    # =========================================================================
    # Plot 5: Unified 2x2 Dashboard Figure
    # =========================================================================
    fig, axs = plt.subplots(2, 2, figsize=(14, 10))
    fig.suptitle("Parallel Performance Analyzer Dashboard\nWorkload: Sum of $n$ numbers (Option 1)", fontsize=16, fontweight='bold')

    # Subplot (0, 0): Execution Time
    for idx, n in enumerate(n_values):
        sub = df[df['n'] == n].sort_values('p')
        axs[0, 0].plot(sub['p'], sub['t_p_sec'], marker=markers[idx], color=colors[idx], label=format_n(n))
    axs[0, 0].set_title("(i) Execution Time ($T_P$) vs. $p$", fontweight='bold')
    axs[0, 0].set_xlabel("Processes ($p$)")
    axs[0, 0].set_ylabel("Execution Time (Seconds)")
    axs[0, 0].set_xticks(p_values)
    axs[0, 0].set_yscale('log')
    axs[0, 0].grid(True, which="both", ls="--", alpha=0.5)
    axs[0, 0].legend(loc='upper right')

    # Subplot (0, 1): Speedup
    axs[0, 1].plot(p_values, p_values, 'k--', label="Ideal ($S = p$)", alpha=0.8)
    for idx, n in enumerate(n_values):
        sub = df[df['n'] == n].sort_values('p')
        axs[0, 1].plot(sub['p'], sub['speedup'], marker=markers[idx], color=colors[idx], label=format_n(n))
    axs[0, 1].set_title("(ii) Speedup ($S$) vs. $p$", fontweight='bold')
    axs[0, 1].set_xlabel("Processes ($p$)")
    axs[0, 1].set_ylabel("Speedup ($S$)")
    axs[0, 1].set_xticks(p_values)
    axs[0, 1].grid(True, ls="--", alpha=0.5)
    axs[0, 1].legend(loc='upper left')

    # Subplot (1, 0): Efficiency
    axs[1, 0].axhline(1.0, color='gray', linestyle=':', label="Ideal ($E=1.0$)", alpha=0.7)
    axs[1, 0].axhline(0.6, color='orange', linestyle='--', label="Target ($E=0.6$)", alpha=0.7)
    for idx, n in enumerate(n_values):
        sub = df[df['n'] == n].sort_values('p')
        axs[1, 0].plot(sub['p'], sub['efficiency'], marker=markers[idx], color=colors[idx], label=format_n(n))
    axs[1, 0].set_title("(iii) Efficiency ($E$) vs. $p$", fontweight='bold')
    axs[1, 0].set_xlabel("Processes ($p$)")
    axs[1, 0].set_ylabel("Efficiency ($E$)")
    axs[1, 0].set_xticks(p_values)
    axs[1, 0].set_ylim(0.0, 1.15)
    axs[1, 0].grid(True, ls="--", alpha=0.5)
    axs[1, 0].legend(loc='lower left')

    # Subplot (1, 1): Overhead
    for idx, n in enumerate(n_values):
        sub = df[df['n'] == n].sort_values('p')
        axs[1, 1].plot(sub['p'], sub['overhead_sec'], marker=markers[idx], color=colors[idx], label=format_n(n))
    axs[1, 1].set_title("(iv) Total Overhead ($T_o$) vs. $p$", fontweight='bold')
    axs[1, 1].set_xlabel("Processes ($p$)")
    axs[1, 1].set_ylabel("Overhead $T_o$ (Seconds)")
    axs[1, 1].set_xticks(p_values)
    axs[1, 1].grid(True, ls="--", alpha=0.5)
    axs[1, 1].legend(loc='upper left')

    fig.tight_layout()
    dashboard_path = os.path.join(output_dir, "dashboard.png")
    fig.savefig(dashboard_path, dpi=300)
    plt.close(fig)
    print(f"[Plot Engine] Saved Dashboard: {dashboard_path}")


if __name__ == "__main__":
    generate_all_plots()
