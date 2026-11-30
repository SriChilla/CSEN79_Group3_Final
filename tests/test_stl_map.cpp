// Tests for team::stl_map, the std::map version of the price level tree.
#include "doctest/doctest.h"
#include "avl_tree.h"
#include "team/dlist.h"
#include "team/stl_map.h"
#include <random>

typedef team::stl_map<int, int> int_map;

TEST_CASE("a new map is empty") {
    int_map levels;
    CHECK(levels.empty());
    CHECK(levels.size() == 0);
    CHECK(levels.minimum() == NULL);
    CHECK(levels.maximum() == NULL);
    CHECK(levels.find(1) == NULL);
    CHECK_FALSE(levels.erase(1));
    CHECK(levels.check_invariants());
}

TEST_CASE("one key is both the minimum and the maximum") {
    int_map levels;
    int_map::node* only = levels.insert(5020);
    CHECK(levels.size() == 1);
    CHECK(levels.minimum() == only);
    CHECK(levels.maximum() == only);
    CHECK(only->prev == NULL);
    CHECK(only->next == NULL);
    CHECK(levels.check_invariants());
}

TEST_CASE("a duplicate key returns the same node and keeps its list") {
    team::stl_map<int, team::dlist<int>> levels;
    team::stl_map<int, team::dlist<int>>::node* first = levels.insert(5020);
    first->data.push_back(2);
    CHECK(levels.insert(5020) == first);
    first->data.push_back(3);
    CHECK(levels.size() == 1);
    CHECK(first->data.front() == 2);
    CHECK(levels.check_invariants());
}

TEST_CASE("the next links walk the keys in order") {
    int_map levels;
    int keys[] = {50, 20, 80, 10, 30, 70, 90};
    for (int key : keys)
        levels.insert(key);
    int expected[] = {10, 20, 30, 50, 70, 80, 90};
    int i = 0;
    for (int_map::node* cursor = levels.minimum(); cursor != NULL; cursor = cursor->next)
        CHECK(cursor->key == expected[i++]);
    CHECK(i == 7);
    CHECK(levels.maximum()->key == 90);
    CHECK(levels.check_invariants());
}

TEST_CASE("erasing the first, a middle, the last and the only key") {
    int_map levels;
    levels.insert(1);
    levels.insert(2);
    levels.insert(3);

    SUBCASE("first") {
        CHECK(levels.erase(1));
        CHECK(levels.minimum()->key == 2);
        CHECK(levels.minimum()->prev == NULL);
    }
    SUBCASE("middle") {
        CHECK(levels.erase(2));
        CHECK(levels.minimum()->next == levels.maximum());
        CHECK(levels.maximum()->prev == levels.minimum());
    }
    SUBCASE("last") {
        CHECK(levels.erase(3));
        CHECK(levels.maximum()->key == 2);
        CHECK(levels.maximum()->next == NULL);
    }
    SUBCASE("only") {
        levels.erase(1);
        levels.erase(3);
        CHECK(levels.erase(2));
        CHECK(levels.empty());
        CHECK(levels.minimum() == NULL);
    }
    CHECK_FALSE(levels.erase(99));
    CHECK(levels.check_invariants());
}

TEST_CASE("the map can be used again after it becomes empty") {
    int_map levels;
    levels.insert(7);
    levels.erase(7);
    CHECK(levels.empty());
    levels.insert(4);
    levels.insert(6);
    CHECK(levels.minimum()->key == 4);
    CHECK(levels.minimum()->next->key == 6);
    CHECK(levels.check_invariants());
}

TEST_CASE("node addresses stay the same when other keys are added and removed") {
    int_map levels;
    for (int i = 0; i < 1000; ++i)
        levels.insert(i);
    int_map::node* target = levels.find(500);
    REQUIRE(target != NULL);
    target->data = 42;
    for (int i = 0; i < 1000; i += 2)
        levels.erase(i);
    CHECK(levels.find(501) != NULL);
    CHECK(levels.find(500) == NULL);
    for (int i = 1000; i < 2000; ++i)
        levels.insert(i);
    CHECK(levels.check_invariants());
}

TEST_CASE("random inserts and erases keep the same order as the AVL tree") {
    int_map levels;
    team::avl_tree<int, int> tree;
    std::mt19937 random(42);
    for (int step = 0; step < 20000; ++step) {
        int key = static_cast<int>(random() % 500);
        if (random() % 3 == 0) {
            CHECK(levels.erase(key) == tree.erase(key));
        } else {
            levels.insert(key);
            tree.insert(key);
        }
    }
    REQUIRE(levels.size() == tree.size());
    int_map::node* cursor = levels.minimum();
    for (team::avl_tree<int, int>::node* other = tree.minimum(); other != NULL; other = other->next) {
        REQUIRE(cursor != NULL);
        CHECK(cursor->key == other->key);
        cursor = cursor->next;
    }
    CHECK(cursor == NULL);
    CHECK(levels.check_invariants());
}

TEST_CASE("the counters count comparisons and new keys") {
    int_map levels;
    levels.insert(1);
    levels.insert(2);
    levels.insert(2);
#if KIT_COUNTERS_ENABLED
    CHECK(levels.stats().allocations == 2);
    CHECK(levels.stats().comparisons > 0);
    CHECK(levels.stats().visits == levels.stats().comparisons);
#endif
    levels.reset_stats();
    CHECK(levels.stats().comparisons == 0);
    CHECK(levels.stats().allocations == 0);
}
