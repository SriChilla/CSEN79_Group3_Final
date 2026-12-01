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
- **Measurement** (seed 42; `bench hash` rows, which time only the index's insert, find and erase calls, taken from one untimed run of the app; machine and settings in `results/README.md`; plot in `results/plots/m3_hash_table.png`):
  - **M1, visits per index operation at N = 100,000 (mine / std::unordered_map):** W1 0.71 / 0.81, W2 0.36 / 0.33, W3 0.68 / 0.77. This counts every insert, find and erase.
  - **M2, N = 1,000 to 1,000,000 (mine, ns per operation):** W1 15.0, 13.0, 17.4, 22.8. W2 16.4, 12.0, 14.4, 19.3. W3 8.7, 6.3, 6.3, 6.3. Visits per operation stay flat (0.69 to 0.74 on W1, 0.30 to 0.36 on W2, 0.67 to 0.69 on W3).
  - **M3, mine vs std::unordered_map at N = 100,000 (ns per operation):** W1 17.4 vs 29.8 (STL 1.72 times slower), W2 14.4 vs 18.8 (1.30 times), W3 6.3 vs 11.9 (1.90 times). At 1,000,000: 1.45, 1.41 and 1.82 times.
  - **M4, every ID a multiple of 1,048,576:** mine took 175, 3,034 and 31,124 ns per operation at 1,000, 10,000 and 100,000 commands, while std::unordered_map stayed at 13.6, 13.2 and 14.0. At 100,000 mine was 2,216 times slower and walked about 16,600 nodes per operation (2.5 billion visits vs 100,016). The whole app took 48,713 ns per command, about 73 times a normal W1 command.
  - **M5, memory per item at N = 100,000 (node plus bucket pointers, before `new` rounds up):** mine 49 / 54 / 52 bytes on W1 / W2 / W3 (40-byte node). std::unordered_map 63 / 59 / 56 (48-byte node, estimated from libc++).
  - **Against the prediction:**
    - The Big-O was right. Work per operation stayed flat on W1, W2 and W3, and on M4 my time grew about 10 times for every 10 times N, which is O(k) per operation.
    - Visits came out under 1 per operation instead of about 1.3 per find. The count includes every insert, and most inserts land in an empty or short bucket, so chains stayed as short as predicted.
    - The STL version was 1.3 to 1.9 times slower, not within 1.2 times. The STL hides its chains, so our wrapper calls `bucket()` and `bucket_size()` before every operation to count visits, and its insert runs a full find first. That is about twice the hashing and chain walking, so part of this gap is our measuring code, not `std::unordered_map` itself.
    - Time was not completely flat. W1 and W2 got 1.3 times slower from 100,000 to 1,000,000 while visits stayed flat, because their tables grew to about 7 MB and 38 MB and no longer fit in the cache. W3 never holds more than 14 orders and stayed at 6.3 ns.
    - The worst case was as bad as predicted: 2,216 times slower with 50,000 resting orders, and std::unordered_map was not affected.
    - Memory came in under 56 to 64 bytes because this measure leaves out what `new` adds to each node. The STL version used 8 to 29% more, not within 10%: on W1 it had just grown to 51,437 buckets for 26,700 items, against my 32,768.
    - The swap changing app time by less than 10% held up. The app only uses my table, so this was not timed directly, but these numbers put it at about 15 ns of a 667 ns W1 command, about 2%.
- **Verdict:** keep my hash table. It was 1.3 to 1.9 times faster than the std::unordered_map version on every normal workload (part of that is our counting wrapper), uses 8 to 29% less memory, and its chains stay short. Its weak spot is the power-of-two bucket count: IDs that share their low bits all land in one bucket, and M4 was 2,216 times slower. Our workloads never do this, but the fix is cheap: mix the key's bits before taking `%` (for example, multiply by a large odd number), or use a prime bucket count like std::unordered_map.

Workloads: `gen_orderbook --workload W1|W2|W3 --n 1000|10000|100000|1000000 --seed 42` and `gen_worst --structure hash --n 1000|10000|100000 --seed 42`.
