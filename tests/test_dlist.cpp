// Tests for team::dlist, the queue of orders at one price level.
#include "doctest/doctest.h"
#include "team/dlist.h"

TEST_CASE("a new list is empty") {
    team::dlist<int> list;
    CHECK(list.size() == 0);
    CHECK(list.empty());
    CHECK(list.check_invariants());
}

TEST_CASE("one element can be added and removed") {
    team::dlist<int> list;
    list.push_back(5);
    CHECK(list.size() == 1);
    CHECK(list.front() == 5);
    CHECK(list.check_invariants());

    list.pop_front();
    CHECK(list.empty());
    CHECK(list.check_invariants());
}

TEST_CASE("orders come out oldest first") {
    team::dlist<int> list;
    list.push_back(1);
    list.push_back(2);
    list.push_back(3);

    CHECK(list.front() == 1);
    list.pop_front();
    CHECK(list.front() == 2);
    list.pop_front();
    CHECK(list.front() == 3);
    list.pop_front();
    CHECK(list.empty());
    CHECK(list.check_invariants());
}

TEST_CASE("duplicate values are kept as separate nodes") {
    team::dlist<int> list;
    list.push_back(7);
    team::dlist<int>::node* middle = list.push_back(7);
    list.push_back(7);
    CHECK(list.size() == 3);

    list.erase(middle);
    CHECK(list.size() == 2);
    CHECK(list.front() == 7);
    CHECK(list.check_invariants());
}

TEST_CASE("erase removes a node from anywhere") {
    team::dlist<int> list;
    team::dlist<int>::node* first = list.push_back(1);
    team::dlist<int>::node* middle = list.push_back(2);
    team::dlist<int>::node* last = list.push_back(3);

    SUBCASE("first") {
        list.erase(first);
        CHECK(list.size() == 2);
        CHECK(list.front() == 2);
        CHECK(list.check_invariants());
    }
    SUBCASE("middle") {
        list.erase(middle);
        CHECK(list.size() == 2);
        CHECK(list.front() == 1);
        list.pop_front();
        CHECK(list.front() == 3);
        CHECK(list.check_invariants());
    }
    SUBCASE("last") {
        list.erase(last);
        CHECK(list.size() == 2);
        list.pop_front();
        CHECK(list.front() == 2);
        CHECK(list.check_invariants());
    }
    SUBCASE("only") {
        list.erase(first);
        list.erase(last);
        list.erase(middle);
        CHECK(list.empty());
        CHECK(list.check_invariants());
    }
}

TEST_CASE("the list can be used again after it becomes empty") {
    team::dlist<int> list;
    list.push_back(1);
    list.pop_front();
    CHECK(list.empty());

    list.push_back(2);
    list.push_back(3);
    CHECK(list.size() == 2);
    CHECK(list.front() == 2);
    CHECK(list.check_invariants());
}

TEST_CASE("front can change the oldest order") {
    team::dlist<int> list;
    list.push_back(100);
    list.front() -= 40;
    CHECK(list.front() == 60);
}

TEST_CASE("clear removes every node") {
    team::dlist<int> list;
    list.push_back(1);
    list.push_back(2);
    list.push_back(3);
    list.clear();
    CHECK(list.empty());
    CHECK(list.check_invariants());

    list.clear();
    CHECK(list.empty());
}

TEST_CASE("counters count the work and reset") {
    team::dlist<int> list;
    team::dlist<int>::node* first = list.push_back(1);
    list.push_back(2);
    list.erase(first);
#if KIT_COUNTERS_ENABLED
    CHECK(list.stats().allocations == 2);
    CHECK(list.stats().moves == 3);
    CHECK(list.stats().visits == 1);
#endif
    list.reset_stats();
    CHECK(list.stats().allocations == 0);
    CHECK(list.stats().moves == 0);
    CHECK(list.stats().visits == 0);
}