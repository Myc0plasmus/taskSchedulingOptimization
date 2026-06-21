import pandas as pd
import numpy as np
import matplotlib.pyplot as plt

# --------------------------------------------------
# Load data
# --------------------------------------------------

df = pd.read_csv("results.csv")

grouped = df.groupby("number_of_jobs")

# --------------------------------------------------
# 1. Mean runtime comparison
# --------------------------------------------------

mean_exact = grouped["exact_time"].mean()
mean_heur = grouped["heuristic_time"].mean()

plt.figure(figsize=(10, 6))
plt.plot(mean_exact.index, mean_exact.values, marker='o', label="Exact")
plt.plot(mean_heur.index, mean_heur.values, marker='o', label="Heuristic")

plt.xlabel("Number of jobs")
plt.ylabel("Mean runtime [us]")
plt.title("Average runtime")
plt.grid(True)
plt.legend()

plt.tight_layout()
plt.savefig("mean_runtime.png")
plt.close()

# --------------------------------------------------
# 2. Runtime boxplots
# --------------------------------------------------

jobs = sorted(df["number_of_jobs"].unique())

exact_data = [
    df[df["number_of_jobs"] == j]["exact_time"]
    for j in jobs
]

heur_data = [
    df[df["number_of_jobs"] == j]["heuristic_time"]
    for j in jobs
]

positions_exact = [j - 0.18 for j in jobs]
positions_heur = [j + 0.18 for j in jobs]

fig, ax = plt.subplots(figsize=(12, 6))

bp_exact = ax.boxplot(
    exact_data,
    positions=positions_exact,
    widths=0.3,
    patch_artist=True
)

bp_heur = ax.boxplot(
    heur_data,
    positions=positions_heur,
    widths=0.3,
    patch_artist=True
)

for box in bp_exact['boxes']:
    box.set_facecolor('lightblue')

for box in bp_heur['boxes']:
    box.set_facecolor('lightcoral')

ax.set_xticks(jobs)
ax.set_xlabel("Number of jobs")
ax.set_ylabel("Runtime [us]")
ax.set_title("Runtime distributions")

# Optional but recommended
# ax.set_yscale('log')

from matplotlib.patches import Patch

ax.legend(
    handles=[
        Patch(facecolor='lightblue', label='Exact'),
        Patch(facecolor='lightcoral', label='Heuristic')
    ]
)

fig.tight_layout()
fig.savefig("runtime_boxplots.png")
plt.close(fig)

# --------------------------------------------------
# 3. Exact statistics
# --------------------------------------------------

exact_mean = grouped["exact_time"].mean()
exact_var = grouped["exact_time"].var()
exact_std = grouped["exact_time"].std()

plt.figure(figsize=(10, 6))

plt.plot(exact_mean.index, exact_mean.values,
         marker='o', label="Mean")

plt.plot(exact_var.index, exact_var.values,
         marker='o', label="Variance")

plt.plot(exact_std.index, exact_std.values,
         marker='o', label="Std Dev")

plt.xlabel("Number of jobs")
plt.ylabel("Value")
plt.title("Exact algorithm statistics")

plt.grid(True)
plt.legend()

plt.tight_layout()
plt.savefig("exact_statistics.png")
plt.close()

# --------------------------------------------------
# 4. Heuristic statistics
# --------------------------------------------------

heur_mean = grouped["heuristic_time"].mean()
heur_var = grouped["heuristic_time"].var()
heur_std = grouped["heuristic_time"].std()

plt.figure(figsize=(10, 6))

plt.plot(heur_mean.index, heur_mean.values,
         marker='o', label="Mean")

plt.plot(heur_var.index, heur_var.values,
         marker='o', label="Variance")

plt.plot(heur_std.index, heur_std.values,
         marker='o', label="Std Dev")

plt.xlabel("Number of jobs")
plt.ylabel("Value")
plt.title("Heuristic algorithm statistics")

plt.grid(True)
plt.legend()

plt.tight_layout()
plt.savefig("heuristic_statistics.png")
plt.close()

# --------------------------------------------------
# 5. Variance of Lmax error
# --------------------------------------------------

df["lmax_error"] = (
    df["heuristic_Lmax"] -
    df["exact_Lmax"]
)

error_variance = (
    df.groupby("number_of_jobs")["lmax_error"]
      .var()
)

plt.figure(figsize=(10, 6))

plt.plot(
    error_variance.index,
    error_variance.values,
    marker='o'
)

plt.xlabel("Number of jobs")
plt.ylabel("Variance")
plt.title("Variance of (Heuristic Lmax - Exact Lmax)")

plt.grid(True)

plt.tight_layout()
plt.savefig("lmax_error_variance.png")
plt.close()

# --------------------------------------------------
# 6. Lmax absolute error
# ---------------------------------------------------

df["lmax_abs_error"] = (df["heuristic_Lmax"] - df["exact_Lmax"]).abs()
mean_error = df.groupby("number_of_jobs")["lmax_abs_error"].mean()

fig, ax = plt.subplots(figsize=(10, 6))

ax.plot(
    mean_error.index,
    mean_error.values,
    marker='o'
)

ax.axhline(0, linestyle='--')

ax.set_xlabel("Number of jobs")
ax.set_ylabel("Mean abs Lmax error (heuristic - exact)")
ax.set_title("Mean abs heuristic error vs exact solution")

ax.grid(True)

fig.tight_layout()
fig.savefig("mean_abs_lmax_error.png")
plt.close(fig)

print("Charts generated.")
