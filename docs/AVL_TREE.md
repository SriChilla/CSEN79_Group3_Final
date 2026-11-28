# Price level AVL tree

Build and test: `cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure`.

`avl_tree/include/avl_tree.h` is a header-only C++17 template. Use integer cents for prices. The tree owns each node and its default-constructed data. Duplicate insertion returns the existing node. Node pointers remain valid through rotations and erasing other nodes; erasing that node invalidates its pointers. Erase price levels only when their order queues are empty.

```cpp
#include "avl_tree.h"
#include "team/dlist.h"
struct Order { int id; int qty; };
struct PriceLevel {
    team::dlist<Order> orders;
    long long total_qty = 0;
};
team::avl_tree<int, PriceLevel> bids, asks;
// Rest an order, saving the returned list node in the ID index:
auto* level = asks.insert(5020);
auto* order = level->data.orders.push_back({2, 200});
level->data.total_qty += order->data.qty;
// Best ask: asks.minimum(); best bid: bids.maximum().
// BOOK: traverse asks from minimum via next, bids from maximum via prev.
// Cancel: use an ID index holding the level and list node pointers,
// subtract remaining qty, erase list node, erase price level if empty.
```

The above statements belong inside a function. Maintain aggregate quantity as orders are filled/cancelled. The tree has no matching or command parsing responsibilities. The uploaded repository did not contain an application main, ID index or history implementation; these remain team integration work.

## Costs (P distinct prices, D displayed levels)

- find, insert, erase: O(log P) worst case.
- best bid/ask: O(1), cached endpoints.
- ordered traversal of D levels: O(D), using next/prev links.
- memory O(P), with two extra neighbor pointers per node.
- FIFO append/removal and indexed cancellation within a price level: O(1); removing an empty price level adds O(log P).

## Counters

`stats()` returns kit counters, `reset_stats()` resets them. Comparisons count key comparisons; visits count nodes examined during search and successor detachment; allocations count node allocations; moves count pointer relinks in rotations (two per rotation); extra rotations counts rotations. These are tree-operation counters, not a count of all pointer writes or all application operations.

## Remaining benchmark work

Compare against std::map and/or an unbalanced BST under W1/W2/W3. This tree predicts logarithmic scaling even for ascending keys; an ordinary BST can be linear. The tests exercise 100,000 ascending keys and compare randomized mutations with std::map. They are correctness tests, not M1–M5 benchmarks. The application swap flag, full benchmarks, DDR measurements and exact command output tests are not implemented in this tree-only iteration.
