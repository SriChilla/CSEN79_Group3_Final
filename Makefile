# FILE: Makefile
# Shortcuts for the live demo. The real build is still CMake; this just runs it
# (or g++ if CMake is not installed). Type "make help" to see every shortcut.
# Each command sits on the same line as its target, after the ";", so no tabs are needed.

SHELL := /bin/bash
BUILD := build
APP := $(BUILD)/app

.PHONY: demo help build test sample demo-alt demo-map same stats cancels worst clean

# Builds, then runs the demo script with the default structures.
demo: build ; @echo "== demo/demo.txt (linked list + AVL tree)"; ./$(APP) demo/demo.txt

# Lists every shortcut.
help: ; @printf '%s\n' "make demo       build, then run the demo script" "make demo-alt   the demo with the std::vector queue (--type=alt)" "make demo-map   the demo with the std::map tree (--tree=map)" "make same       check that every --type and --tree prints the same demo output" "make stats      the demo's STATS lines (counters)" "make sample     check the kit's sample against its expected output" "make test       run the unit tests" "make cancels    M1: work per CANCEL on W1, linked list vs vector" "make worst      M4: every order at one price, linked list vs vector, timed" "make clean      delete the build folder"

# Builds the app, the tests and the workload generator.
build: ; @if command -v cmake > /dev/null; then cmake -S . -B $(BUILD) > /dev/null && cmake --build $(BUILD) -j > /dev/null; else mkdir -p $(BUILD) && $(CXX) -std=c++17 -O2 -Iinclude src/main.cpp -o $(APP) && $(CXX) -std=c++17 -O2 -Iinclude -Ithird_party '-DKIT_BUILD_FLAGS="make"' tests/*.cpp -o $(BUILD)/tests && $(CXX) -std=c++17 -O2 tools/gen_orderbook.cpp -o $(BUILD)/gen_orderbook; fi

# Runs the unit tests from the build folder, so their scratch files stay out of the repo.
test: build ; @cd $(BUILD) && ./tests

# The kit's sample must match the expected output exactly.
sample: build ; @./$(APP) samples/p1_demo.txt | grep -v '^STATS' | diff - tests/scripts/p1_demo.expected.txt && echo "sample matches the expected output"

# The demo with the std::vector queue.
demo-alt: build ; @echo "== demo/demo.txt (std::vector queue + AVL tree)"; ./$(APP) --type=alt demo/demo.txt

# The demo with the std::map tree.
demo-map: build ; @echo "== demo/demo.txt (linked list + std::map tree)"; ./$(APP) --tree=map demo/demo.txt

# Every structure choice prints exactly the same output.
same: build ; @./$(APP) demo/demo.txt > $(BUILD)/demo_main.txt; for flags in "--type=alt" "--tree=map" "--type=alt --tree=map"; do if ./$(APP) $$flags demo/demo.txt | diff -q $(BUILD)/demo_main.txt - > /dev/null; then echo "same output with $$flags"; else echo "DIFFERENT output with $$flags"; fi; done

# The demo's counters.
stats: build ; @(cat demo/demo.txt; echo STATS) | ./$(APP) --stats

# M1: how much work each CANCEL does on W1 (100,000 commands).
cancels: build ; @mkdir -p workloads; ./$(BUILD)/gen_orderbook --workload W1 --n 100000 --seed 42 > workloads/W1.txt; echo "== linked list (--type=main)"; (cat workloads/W1.txt; echo STATS) | ./$(APP) --stats --type=main | grep CANCEL; echo "== vector (--type=alt)"; (cat workloads/W1.txt; echo STATS) | ./$(APP) --stats --type=alt | grep CANCEL

# M4: 50,000 orders at one price, then all cancelled in random order, timed.
worst: build ; @mkdir -p workloads; $(CXX) -std=c++17 -O2 bench/gen_worst.cpp -o $(BUILD)/gen_worst; ./$(BUILD)/gen_worst --structure list --n 100000 --seed 42 > workloads/M4_list.txt; echo "== linked list (--type=main)"; time (cat workloads/M4_list.txt; echo STATS) | ./$(APP) --stats --type=main | grep CANCEL; echo "== vector (--type=alt)"; time (cat workloads/M4_list.txt; echo STATS) | ./$(APP) --stats --type=alt | grep CANCEL

# Deletes the build folder.
clean: ; rm -rf $(BUILD)
