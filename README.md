# AVL tree module

All tree-specific files live here. The original linked list and kit remain outside this folder.

- `include/avl_tree.h`: class declaration, node and public interface
- `include/detail/lifecycle.tpp`: construction, destruction, clear
- `include/detail/search.tpp`: search, comparison, cached endpoints and accessors
- `include/detail/insert.tpp`: insertion
- `include/detail/erase.tpp`: removal and successor handling
- `include/detail/balance.tpp`: heights and rotations
- `include/detail/validation.tpp`: counters and invariant checking
- `tests/test_avl_tree.cpp`: doctest tests
- `docs/`: design and integration notes

Include `#include "avl_tree.h"` in application code. The .tpp files are included by the header; do not compile them independently. The root CMakeLists.txt adds the include directory and test sources.

From the repository root: `cmake -S . -B build`, `cmake --build build`, `ctest --test-dir build --output-on-failure`.

To migrate an older copy, remove the old tree header and tree test after copying this module, so there are no duplicate implementations or tests. Preserve all other team files.
