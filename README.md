# CSEN 79 Group 3: Stock Exchange Order Book

Project 1. A command-line order book in C++17. It reads commands (BUY, SELL, MARKET, CANCEL, BOOK, HISTORY, STATS) from a file or standard input and prints results in the format from `docs/OUTPUT_FORMAT.md`.

## Structures and owners

| Structure | Used for | File | Owner | STL version |
|---|---|---|---|---|
| Doubly linked list | Orders at one price, oldest first | `include/team/dlist.h` | Sri | `include/team/stl_queue.h` (std::vector) |
| AVL tree | Price levels on each side | `include/avl_tree.h` | Yuto | in progress |
| Hash table | Finding an order by its ID | in progress | Yash | in progress |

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
./build/tests
```

## Run the app

```sh
./build/app samples/p1_demo.txt
./build/app < samples/p1_demo.txt
```

Flags:
- `--stats`: print only the STATS lines (`--quiet` also works).
- `--type=main`: the hand-built doubly linked list (the default).
- `--type=alt`: the std::vector queue. Both print the same output. (`--impl=` also works.)

Check the sample against the expected output (no output means it matches):

```sh
./build/app < samples/p1_demo.txt | grep -v '^STATS' | diff - tests/scripts/p1_demo.expected.txt
```

## Demo

```sh
./build/app demo/demo.txt
./build/app --type=alt demo/demo.txt
```

It builds three ask levels, sends one large buy that sweeps all three, cancels what is left of the last order, and tries to cancel an order that was already filled.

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

Timing results (M2 to M4) and the benchmark machine are added with the benchmark program.

## Memory check

```sh
cmake -S . -B build-asan -DSANITIZE=ON
cmake --build build-asan -j
./build-asan/tests > logs/asan_tests.txt 2>&1
./build-asan/app --stats < samples/p1_demo.txt > logs/asan_app.txt 2>&1
```

## Docs

- `docs/DDR_list.md`: design decision record for the order queue (Sri)
- `docs/AVL_TREE.md`: notes on the AVL tree (Yuto)
- `docs/OUTPUT_FORMAT.md`: the required output format (from the kit)
