// Tests for team::dlist, the queue of orders at one price level.
#include <string>
#include <vector>

#include "doctest/doctest.h"
#include "team/dlist.h"
#include "team/orderbook.h"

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

TEST_CASE("erase returns a copy of the removed value") {
    team::dlist<int> list;
    list.push_back(1);
    team::dlist<int>::node* target = list.push_back(2);
    list.push_back(3);
    CHECK(list.erase(target) == 2);
    CHECK(list.size() == 2);
    CHECK(list.check_invariants());
}

TEST_CASE("a handle stays valid while other orders come and go") {
    team::dlist<int> list;
    for (int i = 0; i < 50; ++i)
        list.push_back(i);
    team::dlist<int>::node* keep = list.push_back(500);
    for (int i = 50; i < 100; ++i)
        list.push_back(i);

    for (int i = 0; i < 50; ++i)
        list.pop_front();
    CHECK(list.front() == 500);
    CHECK(list.size() == 51);

    CHECK(list.erase(keep) == 500);
    CHECK(list.front() == 50);
    CHECK(list.check_invariants());
}

TEST_CASE("erasing both ends keeps head and tail correct") {
    team::dlist<int> list;
    team::dlist<int>::node* first = list.push_back(1);
    list.push_back(2);
    team::dlist<int>::node* last = list.push_back(3);

    list.erase(first);
    list.erase(last);
    CHECK(list.size() == 1);
    CHECK(list.front() == 2);
    CHECK(list.check_invariants());

    list.push_back(4);
    list.pop_front();
    CHECK(list.front() == 4);
    CHECK(list.check_invariants());
}

TEST_CASE("a long list keeps its order after erasing every other node") {
    team::dlist<int> list;
    std::vector<team::dlist<int>::node*> handles;
    for (int i = 0; i < 1000; ++i)
        handles.push_back(list.push_back(i));
    for (int i = 1; i < 1000; i += 2)
        list.erase(handles[i]);
    CHECK(list.size() == 500);
    CHECK(list.check_invariants());

    for (int i = 0; i < 1000; i += 2)
    {
        CHECK(list.front() == i);
        list.pop_front();
    }
    CHECK(list.empty());
    CHECK(list.check_invariants());
}

TEST_CASE("the list holds order records with names") {
    team::dlist<team::order> list;
    list.push_back(team::order{1, "alice", 100});
    team::dlist<team::order>::node* bob = list.push_back(team::order{2, "bob", 50});
    list.push_back(team::order{3, "carol", 80});

    list.front().qty -= 30;
    CHECK(list.front().qty == 70);

    team::order removed = list.erase(bob);
    CHECK(removed.id == 2);
    CHECK(removed.user == "bob");
    CHECK(removed.qty == 50);

    list.pop_front();
    CHECK(list.front().user == "carol");
    CHECK(list.check_invariants());
}

TEST_CASE("pop_front and erase each count one visit and one move") {
    team::dlist<int> list;
    list.push_back(1);
    list.push_back(2);
    team::dlist<int>::node* last = list.push_back(3);
    list.reset_stats();

    list.pop_front();
    list.erase(last);
#if KIT_COUNTERS_ENABLED
    CHECK(list.stats().visits == 2);
    CHECK(list.stats().moves == 2);
    CHECK(list.stats().allocations == 0);
#endif
    CHECK(list.front() == 2);
}

TEST_CASE("clear on a long list leaves it ready to use again") {
    team::dlist<int> list;
    for (int i = 0; i < 10000; ++i)
        list.push_back(i);
    list.clear();
    CHECK(list.empty());
    CHECK(list.check_invariants());

    list.push_back(7);
    CHECK(list.size() == 1);
    CHECK(list.front() == 7);
}

TEST_CASE("lists with nodes can be made and destroyed many times") {
    for (int round = 0; round < 100; ++round)
    {
        team::dlist<std::string> list;
        for (int i = 0; i < 100; ++i)
            list.push_back("order " + std::to_string(i));
        CHECK(list.size() == 100);
    }
    CHECK(true);
}
