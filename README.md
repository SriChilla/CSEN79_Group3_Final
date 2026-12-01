# CSEN 79 Group 3: Stock Exchange Order Book

Project 1. A command-line order book in C++17. It reads commands (BUY, SELL, MARKET, CANCEL, BOOK, HISTORY, STATS) from a file or standard input and prints results in the format from `docs/OUTPUT_FORMAT.md`.

## Structures and owners

| Structure | Used for | File | Owner | STL version |
|---|---|---|---|---|
| Doubly linked list | Orders at one price, oldest first | `include/team/dlist.h` | Sri | `include/team/stl_queue.h` (std::vector) |
| AVL tree | Price levels on each side | `include/avl_tree.h` | Yuto | `include/team/stl_map.h` (std::map) |
| Hash table | Finding an order by its ID | `include/team/hash_table.h` | Yash | `include/team/stl_hash_table.h` (std::unordered_map) |

The order book is in `include/team/orderbook.h`, and the command reader is in `include/team/commands.h`.

## Build

With CMake (3.16 or newer):

```sh
cmake -S . -B build
cmake --build build -j
```

Without CMake:

```sh
mkdir -p build
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude src/main.cpp -o build/app
g++ -std=c++17 -O2 -Wall -Wextra -Iinclude -Ithird_party '-DKIT_BUILD_FLAGS="manual"' tests/*.cpp -o build/tests
g++ -std=c++17 -O2 tools/gen_orderbook.cpp -o build/gen_orderbook
```

## Run the tests

```sh
cd build && ./tests && cd ..
```

Running them from `build/` keeps the kit test's scratch files out of the repo. `make test` does the same.

There are 112 test cases:
- `test_dlist.cpp` (17): the hand-built linked list
- `test_stl_queue.cpp` (21): the std::vector queue, plus shared and random tests that run on both queues
- `test_app.cpp` (38): whole scripts on every `--type` and `--tree` combination, bad input, parsing and long random scripts
- `test_avl_tree.cpp` (6) and `test_stl_map.cpp` (9): the AVL tree and its std::map version
- `test_hash_table.cpp` (17): both hash tables
- `test_kit.cpp` (4): the starter kit

## Run the app

```sh
./build/app samples/p1_demo.txt
./build/app < samples/p1_demo.txt
```

Every fill prints a TRADE line and is also saved in the book's trade log, in the order it happened (`order_book::trades()`).

Flags:
- `--stats`: print only the STATS lines (`--quiet` also works).
- `--type=main`: the hand-built doubly linked list (the default).
- `--type=alt`: the std::vector queue. Both print the same output. (`--impl=` also works.)
- `--tree=avl`: the hand-built AVL tree for the price levels (the default).
- `--tree=map`: the std::map version. Both print the same output.

Check the sample against the expected output (no output means it matches):

```sh
./build/app < samples/p1_demo.txt | grep -v '^STATS' | diff - tests/scripts/p1_demo.expected.txt
```

## Live demo

The `Makefile` has shortcuts for the live demo. Each one builds first (with CMake, or g++ if CMake is not installed), then runs. Build once before class so nothing compiles during the demo:

```sh
make build
```

Then, in this order:

```sh
cat demo/demo.txt   # the input: four labeled parts
make demo           # build a small book, sweep three ask levels with one buy, then cancel
make same           # every --type and --tree prints exactly the same output
make cancels        # M1: work per CANCEL on W1, linked list vs vector
make worst          # M4: every order at one price, linked list vs vector, timed
```

`demo/demo.txt` builds three ask levels, sends one large buy that sweeps all three (best price first, then oldest first), cancels what is left of the last order, tries to cancel an order that was already filled, and prints that seller's history.

All shortcuts:

| Command | What it does |
|---|---|
| `make demo` | build, then run `demo/demo.txt` (plain `make` does the same) |
| `make demo-alt` | the demo with the std::vector queue (`--type=alt`) |
| `make demo-map` | the demo with the std::map tree (`--tree=map`) |
| `make same` | check that every `--type` and `--tree` prints the same demo output |
| `make stats` | the demo's STATS lines (counters) |
| `make sample` | check the kit's sample against its expected output |
| `make test` | run the unit tests |
| `make cancels` | M1: work per CANCEL on W1 (100,000 commands), linked list vs vector |
| `make worst` | M4: 50,000 orders at one price, then all cancelled, linked list vs vector, timed |
| `make help` | list these shortcuts |
| `make clean` | delete the build folder |

Without `make`, the demo is `./build/app demo/demo.txt` (add `--type=alt` or `--tree=map` to swap structures).

To try commands on the spot, pipe them in, or run `./build/app` alone, type commands and press Ctrl-D (the output prints after Ctrl-D):

```sh
printf 'SELL a 1 10 50.00\nBUY b 2 15 51.00\nBOOK\n' | ./build/app
```

## Workloads and measurements

Workloads are made with the kit's generator using seed 42. The files are not committed because they are large; the seed makes them again.

```sh
mkdir -p workloads
for w in W1 W2 W3; do ./build/gen_orderbook --workload $w --n 100000 --seed 42 > workloads/$w.txt; done
```

M1 counts for one workload and one list type:

```sh
(cat workloads/W1.txt; echo STATS) | ./build/app --stats --type=main
```

Benchmarks (M2 to M4) are in `results/`: `results/README.md` explains how to run them again and lists the machine.

## Memory check

```sh
mkdir -p logs
cmake -S . -B build-asan -DSANITIZE=ON
cmake --build build-asan -j
cd build-asan && ./tests > ../logs/asan_tests.txt 2>&1 && cd ..
./build-asan/app --stats < samples/p1_demo.txt > logs/asan_app.txt 2>&1
```

A clean log has no `AddressSanitizer` or `LeakSanitizer` lines. Run this on the ECC (Linux), since AddressSanitizer on macOS does not check for leaks.

## Docs

- `docs/DDR_list.md`: design decision record for the order queue (Sri)
- `docs/DDR_tree.md`: design decision record for the price level tree (Yuto)
- `docs/DDR_hash_table.md`: design decision record for the order ID index (Yash)
- `docs/AVL_TREE.md`: notes on the AVL tree (Yuto)
- `docs/OUTPUT_FORMAT.md`: the required output format (from the kit)
