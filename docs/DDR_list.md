# Design Decision Record: Order queue, doubly linked list
Owner: Sri Chilla (CSEN 79 Group 3, Project 1: Order book)

- **Requirement:** At each price, the oldest order fills first. Users can cancel any resting order by its ID, and that should be fast no matter where the order is in line.
- **Operations and frequency:**
  - Add to the back when an order rests (about 65% of W1 commands).
  - Remove from the front when a trade uses up the oldest order (a few percent).
  - Cancel from anywhere (30% of W1, 10% of W2, 47.5% of W3). W3 is set to 90%, but only resting orders get cancelled.
- **Candidates:**
  - **Main Structure:** a doubly linked list. The hash table points to each order's node, so a cancel unlinks it right away.
  - **Alternative (also the STL version):** a std::vector queue. A cancel has to search for the order and shift everything after it.
  - **Rejected:** a singly linked list (it has no prev pointer, so removing a node means walking from the front) and std::deque (removing from the middle is slow).
- **Prediction (k = number of orders at one price):**
  - **Big-O:** the DLL is O(1) to add, pop the front, and cancel. The vector is O(1) to add and pop, but O(k) to cancel.
  - **At N = 100,000:** in W1 (k about 100), vector cancels do about 50 times the work but are only 3 to 5 times slower. W2 within 1.5 times. W3 (k of 1 to 5) a tie.
  - **Scaling and worst case:** vector cancels slow down as N grows. With every order at one price (M4), the vector could be about 10,000 times slower.
  - **Memory:** the list uses about twice the memory of the vector.
- **Measurement** (seed 42; machine and settings in `results/README.md`; plots in `results/plots/`):
  - **M1, list visits per CANCEL at N = 100,000 (average / max):**
    - DLL: 1 / 1 on W1, W2 and W3.
    - Vector: 69.7 / 356 on W1, 32.2 / 544 on W2, 1.0 / 3 on W3. It also shifts about as many orders as it visits.
  - **M2, N = 1,000 to 1,000,000:** time per command stays flat with the DLL (661 to 843 ns on W1, 712 to 791 on W2, 548 to 596 on W3), and so do its list visits per command (about 0.3 on W1 and 0.1 on W2). The vector's list visits per command grow from 0.6 to 29 on W1 and from 0.2 to 30 on W2 as the lines get longer, but its time only reaches 814 to 834 ns at 1,000,000.
  - **M3, DLL vs vector, whole app at N = 100,000 (ns per command):** W1 667 vs 695 (vector 1.04 times slower), W2 713 vs 723 (tie), W3 578 vs 551 (vector 5% faster). At 1,000,000: W1 1.06 times, W2 1.08 times.
  - **M4, every order at one price, then cancelled in random order:** about the same at 1,000 commands, 2.8 times slower at 10,000, and 22 times slower at 100,000 (10,787 vs 499 ns). The vector's list did about 8,300 times the visits and moves (1.25 billion vs 150,000).
  - **M5, memory per resting order:** DLL 80 bytes (64-byte node plus malloc's 16-byte header). Vector 56 bytes per slot, 59 to 92 in practice because of spare capacity. Measured on Linux with g++.
  - **Against the prediction:**
    - The Big-O was right. DLL work per command stayed flat. The vector's grew with line length, and in M4 its extra time grew 10 times from 10,000 to 100,000 commands.
    - The time gaps were much smaller than predicted: 1.04 times on W1 instead of 3 to 5, and 22 times on M4 instead of 10,000. Each command already costs about 500 to 850 ns (reading the line, the tree, the hash table and history), while the vector scans and shifts each order in under 2 ns because the orders sit next to each other in memory.
    - W1 cancels did 70 times the work, not 50, because W1 lines held about 130 orders, not 100. W3 was close to a tie (the vector was 5% faster), as predicted.
    - Memory was about equal, not twice, because each order (with its 32-byte string) is much bigger than the 16 bytes of prev and next pointers.
- **Verdict:** keep the doubly linked list. On normal workloads the two are within about 8% of each other, so the vector gains nothing. The vector has a bad case (one crowded price) that was 22 times slower at 100,000 commands and gets worse as N grows, while the list's cancel stays O(1) every time. Memory is about the same.

Workloads: `gen_orderbook --workload W1|W2|W3 --n 1000|10000|100000|1000000 --seed 42` and `gen_worst --structure list --n 1000|10000|100000 --seed 42`.
