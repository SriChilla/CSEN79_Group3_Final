#!/bin/bash
# FILE: run_all.sh
# Makes every workload from its seed and runs every benchmark into results/results.csv.
# Run from the repo root after a Release build:
#   cmake -S . -B build && cmake --build build && bench/run_all.sh
# The workload files go in workloads/, which git ignores. They can be made again from the seed.

set -e
SEED=42

mkdir -p workloads results
rm -f results/results.csv

# gen_worst is not in CMakeLists.txt, so build it here.
c++ -std=c++17 -O2 -Wall -Wextra bench/gen_worst.cpp -o build/gen_worst

# M2 and M3: W1, W2 and W3 at four sizes, with both --type values.
for w in W1 W2 W3; do
    for n in 1000 10000 100000 1000000; do
        file=workloads/${w}_${n}.txt
        build/gen_orderbook --workload $w --n $n --seed $SEED > $file
        for t in main alt; do
            build/bench app $file $w $t
            build/bench tree $file $w $t
            build/bench hash $file $w $t
        done
    done
done

# M4: one worst case for each structure. These stop at 100,000 because the
# structure they are built to hurt gets very slow.
for s in list tree hash; do
    for n in 1000 10000 100000; do
        file=workloads/M4_${s}_${n}.txt
        build/gen_worst --structure $s --n $n --seed $SEED > $file
        for t in main alt; do
            build/bench app $file M4_$s $t
            if [ "$s" = tree ]; then
                build/bench tree $file M4_$s $t
            fi
            build/bench hash $file M4_$s $t
        done
    done
done

echo "done: results/results.csv"
