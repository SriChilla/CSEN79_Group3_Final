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
- **Measurement (N = 100,000, seed 42):**
  - **M1, list visits per CANCEL (average / max):**
    - DLL: 1 / 1 on W1, W2 and W3.
    - Vector: 69.7 / 356 on W1, 32.2 / 544 on W2, 1.0 / 3 on W3. It also shifts about as many orders as it visits.
  - **M1, other commands:** BUY, SELL and MARKET do about 1 move each with either list. The vector's max jumps to 256 to 512 moves on the pushes where it grows and copies.
  - **M5, memory per resting order:** DLL 80 bytes (64-byte node plus malloc's 16-byte header). Vector 56 bytes per slot, but 59 to 92 bytes in practice because of spare capacity. Measured on Linux with g++.
  - **Against the prediction:**
    - W1 cancels did about 70 times the work, not 50, because W1 lines held about 130 orders, not 100.
    - W3 tied, as predicted.
    - Memory was wrong: the list uses about the same as the vector, not twice. Each order (with its 32-byte string) is much bigger than the 16 bytes of prev and next pointers.
  - **M2 to M4 (timing and worst case):** after benchmarks.
- **Verdict:** after benchmarks.

Workloads: `gen_orderbook --workload W1|W2|W3 --n 100000 --seed 42` (`ob_w1.txt` and `ob_w2.txt` are W1 and W2 with seed 42).