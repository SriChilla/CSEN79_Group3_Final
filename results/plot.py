# FILE: plot.py
# Makes the M2 and M3 plots from results/results.csv into results/plots/.
# Run from the repo root after bench/run_all.sh:   python3 results/plot.py

import csv
import os

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

CSV_FILE = "results/results.csv"
PLOT_DIR = "results/plots"
FOOTER = "Apple M3 Pro, Apple clang 16, -O2 Release, median of 5 runs. Workloads: gen_orderbook and gen_worst, seed 42."

WORKLOADS = ["W1", "W2", "W3"]
COLORS = {"W1": "tab:blue", "W2": "tab:orange", "W3": "tab:green"}


def read_rows():
    rows = []
    with open(CSV_FILE) as f:
        for row in csv.DictReader(f):
            extra = {}
            for pair in row["extra"].split(";"):
                if "=" in pair:
                    key, value = pair.split("=")
                    extra[key] = int(value)
            row["extra"] = extra
            # Hash rows count ID operations in n, so use the command count for N.
            row["commands"] = extra.get("commands", int(row["n"]))
            rows.append(row)
    return rows


def pick(rows, operation, workload, impl):
    found = [r for r in rows if r["operation"] == operation and r["workload"] == workload and r["impl"] == impl]
    return sorted(found, key=lambda r: r["commands"])


def finish(figure, file_name):
    figure.text(0.5, 0.01, FOOTER, ha="center", fontsize=8, color="gray")
    figure.tight_layout(rect=[0, 0.04, 1, 1])
    figure.savefig(os.path.join(PLOT_DIR, file_name), dpi=150)
    plt.close(figure)
    print("wrote", os.path.join(PLOT_DIR, file_name))


# M2: time per command and work per command against N, log-log, for the whole order book.
def plot_m2(rows):
    figure, (left, right) = plt.subplots(1, 2, figsize=(12, 5))
    for w in WORKLOADS:
        for impl, style in [("main", "-o"), ("alt", "--s")]:
            data = pick(rows, "replay", w, impl)
            if not data:
                continue
            n = [r["commands"] for r in data]
            time = [float(r["ns_per_op"]) for r in data]
            work = [(int(r["comparisons"]) + int(r["visits"])) / r["commands"] for r in data]
            label = w + " " + impl
            left.plot(n, time, style, color=COLORS[w], label=label)
            right.plot(n, work, style, color=COLORS[w], label=label)

    left.set_title("M2: time per command vs N (order book replay)")
    left.set_ylabel("time per command (ns)")
    right.set_title("M2: comparisons + visits per command vs N")
    right.set_ylabel("comparisons + visits per command")
    for axis in (left, right):
        axis.set_xscale("log")
        axis.set_yscale("log")
        axis.set_xlabel("N (commands)")
        axis.grid(True, which="both", alpha=0.3)
        axis.legend(title="workload, --type", fontsize=8)
    finish(figure, "m2_scaling.png")


# M3: main against alt on every workload at one N, as grouped bars.
def plot_m3(rows, operation, worst, n, title, main_label, alt_label, file_name):
    names = WORKLOADS + [worst]
    main_times = []
    alt_times = []
    for w in names:
        main_row = [r for r in pick(rows, operation, w, "main") if r["commands"] == n]
        alt_row = [r for r in pick(rows, operation, w, "alt") if r["commands"] == n]
        main_times.append(float(main_row[0]["ns_per_op"]) if main_row else 0)
        alt_times.append(float(alt_row[0]["ns_per_op"]) if alt_row else 0)

    figure, axis = plt.subplots(figsize=(8, 5))
    x = list(range(len(names)))
    main_bars = axis.bar([i - 0.2 for i in x], main_times, 0.4, label=main_label)
    alt_bars = axis.bar([i + 0.2 for i in x], alt_times, 0.4, label=alt_label)
    axis.bar_label(main_bars, fmt="%.0f", fontsize=8)
    axis.bar_label(alt_bars, fmt="%.0f", fontsize=8)
    axis.set_xticks(x)
    axis.set_xticklabels(names)
    axis.set_yscale("log")
    axis.set_xlabel("workload (N = {:,} commands)".format(n))
    axis.set_ylabel("time per operation (ns, log scale)")
    axis.set_title(title)
    axis.grid(True, axis="y", which="both", alpha=0.3)
    axis.legend()
    finish(figure, file_name)


def main():
    os.makedirs(PLOT_DIR, exist_ok=True)
    rows = read_rows()
    plot_m2(rows)
    plot_m3(rows, "replay", "M4_list", 100000,
            "M3: order queue at each price, whole order book replay",
            "main: dlist (hand-built linked list)", "alt: stl_queue (std::vector)",
            "m3_queue.png")
    plot_m3(rows, "tree_replay", "M4_tree", 100000,
            "M3: price level tree, whole order book replay",
            "main: avl_tree (hand-built AVL tree)", "alt: stl_map (std::map)",
            "m3_tree.png")
    plot_m3(rows, "id_index", "M4_hash", 100000,
            "M3: order ID index, insert/find/erase only",
            "main: hash_table (hand-built)", "alt: stl_hash_table (std::unordered_map)",
            "m3_hash_table.png")


main()
