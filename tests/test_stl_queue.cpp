// Tests for team::stl_queue, the std::vector version of the order queue.
// The shared tests run on both queues, since they have the same functions.
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "doctest/doctest.h"
#include "team/dlist.h"
#include "team/orderbook.h"
#include "team/stl_queue.h"

typedef team::dlist<int> list_queue;
typedef team::stl_queue<int> vector_queue;

TEST_CASE_TEMPLATE("a new queue is empty", Queue, list_queue, vector_queue) {
    Queue queue;
    CHECK(queue.size() == 0);
    CHECK(queue.empty());
    CHECK(queue.check_invariants());
}

TEST_CASE_TEMPLATE("entries come out oldest first", Queue, list_queue, vector_queue) {
    Queue queue;
    for (int i = 1; i <= 5; ++i)
        queue.push_back(i);
    for (int i = 1; i <= 5; ++i)
    {
        CHECK(queue.front() == i);
        queue.pop_front();
        CHECK(queue.check_invariants());
    }
    CHECK(queue.empty());
}

TEST_CASE_TEMPLATE("erase removes an entry from anywhere", Queue, list_queue, vector_queue) {
    Queue queue;
    typename Queue::handle first = queue.push_back(1);
    typename Queue::handle middle = queue.push_back(2);
    typename Queue::handle last = queue.push_back(3);

    SUBCASE("first") {
        CHECK(queue.erase(first) == 1);
        CHECK(queue.front() == 2);
    }
    SUBCASE("middle") {
        CHECK(queue.erase(middle) == 2);
        queue.pop_front();
        CHECK(queue.front() == 3);
    }
    SUBCASE("last") {
        CHECK(queue.erase(last) == 3);
        queue.pop_front();
        CHECK(queue.front() == 2);
    }
    SUBCASE("only") {
        queue.erase(middle);
        queue.erase(first);
        queue.erase(last);
        CHECK(queue.empty());
    }
    CHECK(queue.check_invariants());
}

TEST_CASE_TEMPLATE("duplicate values stay separate entries", Queue, list_queue, vector_queue) {
    Queue queue;
    queue.push_back(7);
    typename Queue::handle second = queue.push_back(7);
    queue.push_back(7);
    queue.erase(second);
    CHECK(queue.size() == 2);
    CHECK(queue.front() == 7);
    CHECK(queue.check_invariants());
}

TEST_CASE_TEMPLATE("the queue can be used again after it becomes empty", Queue, list_queue, vector_queue) {
    Queue queue;
    queue.push_back(1);
    queue.pop_front();
    CHECK(queue.empty());

    typename Queue::handle later = queue.push_back(2);
    queue.push_back(3);
    CHECK(queue.erase(later) == 2);
    CHECK(queue.front() == 3);
    CHECK(queue.check_invariants());
}

TEST_CASE_TEMPLATE("clear removes every entry", Queue, list_queue, vector_queue) {
    Queue queue;
    for (int i = 0; i < 100; ++i)
        queue.push_back(i);
    queue.clear();
    CHECK(queue.empty());
    CHECK(queue.check_invariants());
    queue.push_back(9);
    CHECK(queue.front() == 9);
}

TEST_CASE_TEMPLATE("front can change the oldest entry", Queue, list_queue, vector_queue) {
    Queue queue;
    queue.push_back(100);
    queue.push_back(200);
    queue.front() -= 40;
    CHECK(queue.front() == 60);
}

TEST_CASE_TEMPLATE("random pushes, pops and erases match a simple reference", Queue, list_queue, vector_queue) {
    Queue queue;
    std::vector<std::pair<typename Queue::handle, int> > reference;
    std::mt19937 random(42);

    for (int step = 0; step < 20000; ++step)
    {
        int choice = static_cast<int>(random() % 10);
        if (choice < 6 || reference.empty())
        {
            reference.push_back(std::make_pair(queue.push_back(step), step));
        }
        else if (choice < 8)
        {
            CHECK(queue.front() == reference.front().second);
            queue.pop_front();
            reference.erase(reference.begin());
        }
        else
        {
            std::size_t pick = random() % reference.size();
            CHECK(queue.erase(reference[pick].first) == reference[pick].second);
            reference.erase(reference.begin() + pick);
        }
        REQUIRE(queue.size() == reference.size());
        if (!reference.empty())
            CHECK(queue.front() == reference.front().second);
    }
    CHECK(queue.check_invariants());
}

TEST_CASE("the vector queue keeps its tickets working after it compacts") {
    vector_queue queue;
    for (int i = 0; i < 5; ++i)
        queue.push_back(i);
    queue.pop_front();
    queue.pop_front();
    queue.pop_front();
    CHECK(queue.size() == 2);
    CHECK(queue.check_invariants());

    CHECK(queue.erase(4) == 4);
    CHECK(queue.front() == 3);
    CHECK(queue.size() == 1);
    CHECK(queue.check_invariants());
}

TEST_CASE("the vector queue never gives out the same ticket twice") {
    vector_queue queue;
    vector_queue::handle a = queue.push_back(1);
    queue.pop_front();
    vector_queue::handle b = queue.push_back(2);
    queue.clear();
    vector_queue::handle c = queue.push_back(3);
    CHECK(a < b);
    CHECK(b < c);
}

TEST_CASE("the vector queue counts a search visit per entry it checks and a move per entry it shifts") {
    vector_queue queue;
    for (int i = 0; i < 5; ++i)
        queue.push_back(i);
    queue.reset_stats();

    queue.erase(2);
#if KIT_COUNTERS_ENABLED
    CHECK(queue.stats().visits == 3);
    CHECK(queue.stats().moves == 2);
#endif
    CHECK(queue.size() == 4);
}

TEST_CASE("the vector queue holds order records with names") {
    team::stl_queue<team::order> queue;
    queue.push_back(team::order{1, "alice", 100});
    team::stl_queue<team::order>::handle bob = queue.push_back(team::order{2, "bob", 50});
    queue.push_back(team::order{3, "carol", 80});

    team::order removed = queue.erase(bob);
    CHECK(removed.user == "bob");
    CHECK(removed.qty == 50);
    queue.pop_front();
    CHECK(queue.front().user == "carol");
    CHECK(queue.check_invariants());
}

TEST_CASE("both queues give the same results for the same random steps") {
    list_queue list;
    vector_queue vec;
    std::vector<std::pair<list_queue::handle, vector_queue::handle> > live;
    std::mt19937 random(7);

    for (int step = 0; step < 5000; ++step)
    {
        int choice = static_cast<int>(random() % 4);
        if (choice < 2 || live.empty())
        {
            live.push_back(std::make_pair(list.push_back(step), vec.push_back(step)));
        }
        else if (choice == 2)
        {
            CHECK(list.front() == vec.front());
            list.pop_front();
            vec.pop_front();
            live.erase(live.begin());
        }
        else
        {
            std::size_t pick = random() % live.size();
            CHECK(list.erase(live[pick].first) == vec.erase(live[pick].second));
            live.erase(live.begin() + pick);
        }
        REQUIRE(list.size() == vec.size());
    }
    CHECK(list.check_invariants());
    CHECK(vec.check_invariants());
}
