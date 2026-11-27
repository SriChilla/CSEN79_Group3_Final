# Design Decision Record: Order queue, doubly linked list
Owner: Sri Chilla (CSEN 79 Group 3, Project 1: Order book)

- **Requirement:** At each price, the oldest order fills first. Users can cancel any resting order by its ID, and that should be fast no matter where the order is in line.
- **Operations and frequency:**
  - Add to the back when an order rests (about 65% of W1 commands).
  - Remove from the front when a trade uses up the oldest order (a few percent).
  - Cancel from anywhere (30% of W1, 10% of W2, 47.5% of W3). W3 is set to 90%, but only resting orders get cancelled.
- **Candidates:**
  - **Chosen:** a doubly linked list. The hash table points to each order's node, so a cancel unlinks it right away.
  - **Alternative:** a std::vector queue. A cancel has to search for the order and shift everything after it.
  - **STL baseline:** std::list. Rejected: a singly linked list (removing needs the previous node) and std::deque (slow to remove from the middle).
- **Prediction (k = number of orders at one price):**
  - **Big-O:** the list and std::list are O(1) to add, pop the front, and cancel. The vector is O(1) to add and pop, but O(k) to cancel.
  - **At N = 100,000:** in W1 (k about 100), vector cancels do about 50 times the work but are only 3 to 5 times slower. W2 within 1.5 times. W3 (k of 1 to 5) a tie.
  - **Scaling and worst case:** vector cancels slow down as N grows. With every order at one price (M4), the vector could be about 10,000 times slower.
  - **Memory:** the list uses about twice the memory of the vector. Our list and std::list should be within 10%.
- **Measurement:** M1 to M5, after benchmarks.
- **Verdict:** after benchmarks.

Workloads: `gen_orderbook --workload W1|W2|W3 --n 100000 --seed 42` (`ob_w1.txt` and `ob_w2.txt` are W1 and W2 with seed 42).
