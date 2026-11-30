# Benchmark results

- `results.csv`: one row per benchmark run, written by `bench/bench.cpp` with `kit::CsvWriter`.
- `plots/m2_scaling.png`: M2, time per command and comparisons + visits per command against N, on log-log axes.
- `plots/m3_queue.png`: M3, `dlist` against `stl_queue` (whole order book, `--type=main|alt`).
- `plots/m3_tree.png`: M3, `avl_tree` against `stl_map` (whole order book, `--tree=avl|map`).
- `plots/m3_hash_table.png`: M3, `hash_table` against `stl_hash_table` (order ID index operations only).

## How to make them again

```
cmake -S . -B build && cmake --build build
bench/run_all.sh
python3 results/plot.py
```

`run_all.sh` writes every workload into `workloads/` (ignored by git) and then runs `bench` on each one:

- W1, W2, W3: `gen_orderbook --workload W1|W2|W3 --n 1000|10000|100000|1000000 --seed 42`
- M4: `gen_worst --structure list|tree|hash --n 1000|10000|100000 --seed 42`

`bench app` times the whole order book replaying every command. `bench tree` does the same with
`avl_tree` (main) or `stl_map` (alt) for the price levels, in `tree_replay` rows. `bench hash` times only the order ID index
(insert, find, erase), using the operations the app does on that workload. In hash rows, `n` is the number of
ID operations and `extra` has `commands`, the number of commands in the workload.

## Machine

Apple M3 Pro, macOS, Apple clang 16.0.0, CMake Release build (`-O2`), counters on. Each time is the median of 5 runs after one warm-up run.
