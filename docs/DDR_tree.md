# Design Decision Record: Price levels, AVL tree
Owner: Yuto (CSEN 79 Group 3, Project 1: Order book)

- **Requirement:** Every incoming order needs the best opposite price right away. A new price level has to be added when an order rests at a new price, and removed when its last order leaves. `BOOK` prints the best levels in price order without sorting.
- **Operations and frequency** (W1, W2, W3 at N = 100,000, seed 42):
  - Find the best price on every BUY, SELL and MARKET (about 69% of W1, 89% of W2, 52% of W3).
  - Find or add a level when an order rests (61% of W1, 86% of W2, 49% of W3). Most of these find a level that is already there.
  - Erase a level when its last order fills or is cancelled. This happens often in W3, where most prices hold only 1 to 5 orders.
  - Walk the best 5 levels on each side for `BOOK` (about 0.5% of commands).
  - Size: W1 uses about 160 prices per side. In W2 the bids keep moving up, so the bid side grows to about 10,000 levels. W3 uses about 175 prices, with only a few open at once.
- **Candidates:**
  - **Main structure:** an AVL tree (`avl_tree.h`). Bids are stored under -price, so the best price on both sides is the smallest key. The tree keeps cached `minimum()` and prev/next links, so the best price is O(1) and `BOOK` just follows next links.
  - **Alternative (also the STL version):** `std::map`, a red-black tree (`stl_map.h`), with the same functions and the same prev/next links.
  - **Rejected:** an unbalanced BST (rising prices in W2 turn it into a chain, so every insert is O(L)), a sorted vector (adding or removing a level shifts everything after it), a heap (no ordered walk for `BOOK`, and removing a middle level is O(L)), and a hash map (no order at all).
- **Prediction (L = number of price levels on one side):**
  - **Big-O:** both trees are O(1) for the best price and O(log L) to find, add or remove a level. An AVL tree is more strictly balanced (height at most about 1.44 log L, against 2 log L for red-black), but it can rotate more on each change.
  - **At N = 100,000:** the AVL tree's compare checks `<` and then `>`, so it should count about 1.3 to 1.5 times the comparisons of `std::map`, which does one comparison per node: about 10 against 8 per search on W1, and about 20 against 15 on W2's bid side. The tree is a small part of each command (parsing, the order lists and the hash table do most of the work), so the two should be within 10% in time on W1, W2 and W3.
  - **Scaling and worst case:** time per command grows only as log L, so it should stay close to flat from N = 1,000 to 1,000,000. The worst case for a tree is prices that only go up (M4: every order at a new, higher price). Both trees rebalance, so both should stay O(log L) and within 1.5 times of each other. An unbalanced BST would need about 50,000 comparisons per insert at 100,000 levels.
  - **Memory:** each level holds its order list and total, about 112 bytes. An AVL node adds the key, four pointers and the height (about 160 bytes in all). A `std::map` node adds the key twice, prev/next and the red-black header (about 176 bytes), so about 10% more per level.
- **Measurement** (seed 42; `bench tree` rows, `--tree=avl|map`; machine and settings in `results/README.md`; plot in `results/plots/m3_tree.png`). Parts 1 to 4 were written before the tree benchmark was run, but were committed in the same push as these results.
  - **M1, tree comparisons per command at N = 100,000 (AVL / std::map):** W1 5.4 / 5.4, W2 10.6 / 13.7, W3 1.9 / 1.9, M4 31.4 / 55.5. The AVL tree did 1,001 rotations on W1, 10,892 on W2 and 99,983 on M4 (about one per new level when prices only go up).
  - **M2, N = 1,000 to 1,000,000:** time per command stays flat with the AVL tree (647 to 790 ns on W1, 710 to 789 on W2, 547 to 589 on W3). Comparisons per command stay near 5 on W1, where the number of prices is fixed, and grow from 7 to 12 on W2 as the bid side grows. On M4 they go 18, 25, 31 for 1,000, 10,000 and 100,000 levels, about 7 more for every 10 times L, which is O(log L).
  - **M3, AVL vs std::map, whole app at N = 100,000 (ns per command):** W1 664 vs 658, W2 710 vs 711, W3 547 vs 553. At 1,000,000: W1 742 vs 758, W2 759 vs 747. Every pair is within 3%.
  - **M4, every order at a new, higher price:** 746 vs 746 ns at 1,000 commands, 722 vs 706 at 10,000, and 745 vs 709 at 100,000 (std::map 5% faster). Neither tree slows down as L grows.
  - **M5, memory per price level:** AVL 176 bytes (160-byte node plus malloc's 16-byte header). std::map 192 bytes, 9% more. Measured on Linux with g++.
  - **Against the prediction:**
    - Time was right: the two trees are within 3% on W1, W2 and W3, and both stay O(log L) on rising prices.
    - Comparisons went the other way. The AVL tree did the same number as std::map on W1 and W3, and fewer on W2 (0.77 times) and M4 (0.57 times). On the Mac, std::map's insert also compares both ways at each node, and a red-black tree is less tightly balanced, so it is deeper, most of all when prices only go up.
    - On M4, std::map was 5% faster even with 1.8 times the comparisons. The AVL tree rotates on almost every new level there, and its insert is recursive, while a red-black tree mostly recolors.
    - Memory was right: std::map uses about 10% more per level.
- **Verdict:** keep the AVL tree. It is as fast as std::map on every normal workload, does up to 1.8 times fewer comparisons, uses 9% less memory per level, and stays balanced when prices only go up. std::map's 5% lead on rising prices is small, and a non-recursive insert would likely close it.

Workloads: `gen_orderbook --workload W1|W2|W3 --n 1000|10000|100000|1000000 --seed 42` and `gen_worst --structure tree --n 1000|10000|100000 --seed 42`.
