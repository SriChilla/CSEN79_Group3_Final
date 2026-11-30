# Design Decision Record: Order ID index, hash table
Owner: Yash (CSEN 79 Group 3, Project 1: Order book)

- **Requirement:** `CANCEL <id>` has to find a resting order right away, no matter how many orders are in the book or where the order sits. When an order fills completely, it has to be removed from the index too.
- **Operations and frequency** (counted from the app's output on each workload, N = 100,000, seed 42):
  - Insert when an order rests: 61% of W1 commands, 86% of W2, 49% of W3.
  - Find on every `CANCEL`: 30% of W1, 10% of W2, 47% of W3. About 12% of W1's cancels miss (the order already filled).
  - Erase when a cancel works or an order fills completely: 34% of W1, 12% of W2, 49% of W3.
  - The table only holds orders that are resting. At the end of the run that is about 27,000 in W1, 74,000 in W2 and 2 in W3.
- **Candidates:**
  - **Main structure:** a hash table with chaining (`hash_table.h`). It starts with 16 buckets, and each bucket is a singly linked list. When there are more items than buckets, the bucket count doubles, so the load factor stays between 0.5 and 1.
  - **Alternative (also the STL version):** `std::unordered_map` (`stl_hash_table.h`), which is also a chained hash table but uses a prime number of buckets.
  - **Rejected:** a balanced tree keyed by ID (O(log k) per operation instead of O(1)). An array indexed by ID (IDs can have up to 15 digits). No index at all (a cancel would have to search the whole book).
- **Prediction (k = number of resting orders, α = load factor):**
  - **Big-O:** both tables are O(1) on average for insert, find and erase. A successful find walks about 1 + α/2 nodes (1.25 to 1.5), and a miss walks about α nodes. Worst case is O(k), when every key lands in one bucket. A tree keyed by ID would be O(log k), about 15 comparisons at k = 27,000.
  - **At N = 100,000:** my table and `std::unordered_map` within 1.2 times of each other on W1, W2 and W3, with about 1.3 visits per find. Swapping the table changes total app time by less than 10%, because the price levels and order lists do most of the work. A tree index would do about 10 times the comparisons and be 2 to 4 times slower.
  - **Scaling and worst case:** time per operation stays flat from N = 1,000 to 1,000,000, with a small jump each time the table doubles. My table uses `key % buckets` with a power-of-two bucket count, so IDs that are all multiples of 1,048,576 land in one bucket and every operation becomes O(k). With thousands of resting orders, that should be thousands of times slower. `std::unordered_map` uses prime bucket counts, so it should not be affected.
  - **Memory:** a node is 8 (key) + 24 (resting info) + 8 (next) = 40 bytes, rounded up to 48 by `new`, plus 8 to 16 bytes of bucket pointers per item. That is about 56 to 64 bytes per order. `std::unordered_map` also stores the hash in each node, but should come out about the same, within 10%.
- **Measurement:** M1 to M5, after benchmarks.
- **Verdict:** after benchmarks.

Workloads: `gen_orderbook --workload W1|W2|W3 --n 100000 --seed 42`.
