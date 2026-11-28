// Tests for team::avl_tree, the sorted price levels of the order book.
#include "doctest/doctest.h"
#include "avl_tree.h"
#include "team/dlist.h"
#include <map>
#include <random>

TEST_CASE("a new tree is empty") {
    team::avl_tree<int, int> tree;
    CHECK(tree.empty());
    CHECK(tree.minimum() == NULL);
    CHECK(tree.maximum() == NULL);
    CHECK_FALSE(tree.erase(1));
    CHECK(tree.check_invariants());
}

TEST_CASE("duplicate prices use the same FIFO list") {
    team::avl_tree<int, team::dlist<int>> tree;
    team::avl_tree<int, team::dlist<int>>::node* first = tree.insert(5020);
    first->data.push_back(2);
    CHECK(tree.insert(5020) == first);
    first->data.push_back(3);
    CHECK(tree.size() == 1);
    CHECK(first->data.front() == 2);
    first->data.pop_front();
    CHECK(first->data.front() == 3);
    CHECK(tree.erase(5020));
    CHECK(tree.empty());
    CHECK(tree.check_invariants());
}

TEST_CASE("all four AVL rotations preserve price order") {
    int prices[][3] = {{3, 2, 1}, {1, 2, 3}, {3, 1, 2}, {1, 3, 2}};
    for (const auto& sequence : prices) {
        team::avl_tree<int, int> tree;
        for (int price : sequence)
            tree.insert(price);
        CHECK(tree.height() == 2);
        CHECK(tree.minimum()->key == 1);
        CHECK(tree.maximum()->key == 3);
        CHECK(tree.check_invariants());
    }
}

TEST_CASE("ascending prices stay balanced and node addresses stay stable") {
    team::avl_tree<int, int> tree;
    for (int i = 0; i < 100000; ++i)
        tree.insert(i);
    CHECK(tree.height() <= 24);
    CHECK(tree.check_invariants());
    team::avl_tree<int, int>::node* target = tree.find(50001);
    REQUIRE(target != NULL);
    target->data = 42;
    CHECK(tree.erase(50000));
    CHECK(tree.find(50001) == target);
    CHECK(target->data == 42);
    CHECK(tree.erase(0));
    CHECK(tree.erase(99999));
    CHECK(tree.check_invariants());
    CHECK(tree.minimum()->key == 1);
    CHECK(tree.maximum()->key == 99998);
    tree.clear();
    CHECK(tree.empty());
    CHECK(tree.check_invariants());
    tree.insert(10);
    CHECK(tree.check_invariants());
}

TEST_CASE("random tree operations match std::map") {
    team::avl_tree<int, int> tree;
    std::map<int, int> reference;
    std::mt19937 rng(42);
    for (int i = 0; i < 5000; ++i) {
        int price = rng() % 500;
        if (rng() % 2) {
            tree.insert(price);
            reference.emplace(price, 0);
        }
        else
            CHECK(tree.erase(price) == (reference.erase(price) != 0));
        REQUIRE(tree.check_invariants());
        CHECK(tree.size() == reference.size());
        team::avl_tree<int, int>::node* cursor = tree.minimum();
        for (const auto& entry : reference) {
            REQUIRE(cursor != NULL);
            CHECK(cursor->key == entry.first);
            cursor = cursor->next;
        }
        CHECK(cursor == NULL);
    }
}

TEST_CASE("tree counters count work and reset") {
    team::avl_tree<int, int> tree;
    tree.insert(1);
    tree.insert(2);
    tree.insert(3);
#if KIT_COUNTERS_ENABLED
    CHECK(tree.stats().allocations == 3);
    CHECK(tree.stats().comparisons > 0);
    CHECK(tree.stats().visits > 0);
#endif
    tree.reset_stats();
    CHECK(tree.stats().allocations == 0);
    CHECK(tree.stats().comparisons == 0);
    CHECK(tree.stats().visits == 0);
}
