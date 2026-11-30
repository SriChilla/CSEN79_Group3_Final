// Tests for team::hash_table and team::stl_hash_table, the order ID index.
// Every test runs on both tables, since they have the same functions.
#include <cstdlib>
#include <unordered_map>

#include "doctest/doctest.h"
#include "team/hash_table.h"
#include "team/stl_hash_table.h"

typedef team::hash_table<long long, int> my_table;
typedef team::stl_hash_table<long long, int> stl_table;

TEST_CASE_TEMPLATE("a new table is empty", Table, my_table, stl_table) {
    Table table;
    CHECK(table.size() == 0);
    CHECK(table.empty());
    CHECK(table.find(1) == NULL);
    CHECK(table.erase(1) == false);
    CHECK(table.check_invariants());
}

TEST_CASE_TEMPLATE("one element can be added, found and removed", Table, my_table, stl_table) {
    Table table;
    CHECK(table.insert(5, 50));
    CHECK(table.size() == 1);
    CHECK(!table.empty());
    REQUIRE(table.find(5) != NULL);
    CHECK(*table.find(5) == 50);
    CHECK(table.find(6) == NULL);
    CHECK(table.check_invariants());

    CHECK(table.erase(5));
    CHECK(table.empty());
    CHECK(table.find(5) == NULL);
    CHECK(table.check_invariants());
}

TEST_CASE_TEMPLATE("a duplicate key is refused and keeps the first value", Table, my_table, stl_table) {
    Table table;
    CHECK(table.insert(7, 1));
    CHECK(table.insert(7, 2) == false);
    CHECK(table.size() == 1);
    CHECK(*table.find(7) == 1);
    CHECK(table.check_invariants());
}

TEST_CASE_TEMPLATE("a value can be changed through find", Table, my_table, stl_table) {
    Table table;
    table.insert(3, 30);
    *table.find(3) = 31;
    CHECK(*table.find(3) == 31);
    CHECK(table.check_invariants());
}

// 0, 16 and 32 all land in bucket 0 of a 16 bucket table, so they share one chain.
// The newest key is at the front of the chain and the oldest at the back.
TEST_CASE_TEMPLATE("erase removes the first, last or only element", Table, my_table, stl_table) {
    Table table;

    SUBCASE("only") {
        table.insert(16, 1);
        CHECK(table.erase(16));
        CHECK(table.empty());
        CHECK(table.check_invariants());
    }

    SUBCASE("first") {
        table.insert(0, 1);
        table.insert(16, 2);
        table.insert(32, 3);
        CHECK(table.erase(32));
        CHECK(table.find(32) == NULL);
        CHECK(*table.find(0) == 1);
        CHECK(*table.find(16) == 2);
        CHECK(table.size() == 2);
        CHECK(table.check_invariants());
    }

    SUBCASE("middle") {
        table.insert(0, 1);
        table.insert(16, 2);
        table.insert(32, 3);
        CHECK(table.erase(16));
        CHECK(table.find(16) == NULL);
        CHECK(*table.find(0) == 1);
        CHECK(*table.find(32) == 3);
        CHECK(table.check_invariants());
    }

    SUBCASE("last") {
        table.insert(0, 1);
        table.insert(16, 2);
        table.insert(32, 3);
        CHECK(table.erase(0));
        CHECK(table.find(0) == NULL);
        CHECK(*table.find(16) == 2);
        CHECK(*table.find(32) == 3);
        CHECK(table.check_invariants());
    }

    SUBCASE("a key that is not there") {
        table.insert(0, 1);
        CHECK(table.erase(48) == false);
        CHECK(table.size() == 1);
        CHECK(table.check_invariants());
    }
}

TEST_CASE_TEMPLATE("the table can be used again after it is empty", Table, my_table, stl_table) {
    Table table;
    for (long long key = 1; key <= 100; ++key)
        table.insert(key, 1);

    SUBCASE("after erasing every key") {
        for (long long key = 1; key <= 100; ++key)
            CHECK(table.erase(key));
    }

    SUBCASE("after clear") {
        table.clear();
    }

    CHECK(table.empty());
    CHECK(table.check_invariants());
    CHECK(table.insert(1, 2));
    CHECK(*table.find(1) == 2);
    CHECK(table.size() == 1);
    CHECK(table.check_invariants());
}

TEST_CASE("the table doubles its buckets when it gets full") {
    my_table table;
    CHECK(table.bucket_count() == 16);
    for (long long key = 0; key < 16; ++key)
        table.insert(key, 0);
    CHECK(table.bucket_count() == 16);

    table.insert(16, 0);
    CHECK(table.bucket_count() == 32);
    CHECK(table.stats().extra.at("rehashes") == 1);
    for (long long key = 0; key <= 16; ++key)
        CHECK(table.find(key) != NULL);
    CHECK(table.check_invariants());
}

TEST_CASE("keys that share a bucket are all walked") {
    my_table table;
    for (long long key = 0; key < 5; ++key)
        table.insert(key * 1048576, 0);
    table.reset_stats();

    // Every key is a multiple of the bucket count, so all 5 are in bucket 0.
    // The oldest key is at the back of the chain, so finding it walks all 5 nodes.
    table.find(0);
    CHECK(table.stats().visits == 5);
    CHECK(table.stats().comparisons == 5);
}

TEST_CASE("counters count allocations and can be reset") {
    my_table table;
    table.insert(1, 0);
    table.insert(2, 0);
    CHECK(table.stats().allocations == 3);  // the bucket array and two nodes
    table.reset_stats();
    CHECK(table.stats().allocations == 0);
    CHECK(table.stats().visits == 0);
}

TEST_CASE_TEMPLATE("random inserts and erases match std::unordered_map", Table, my_table, stl_table) {
    Table table;
    std::unordered_map<long long, int> expected;
    std::srand(79);
    for (int step = 0; step < 20000; ++step)
    {
        long long key = std::rand() % 2000;
        int choice = std::rand() % 3;
        if (choice == 0)
        {
            bool added = expected.insert(std::make_pair(key, step)).second;
            CHECK(table.insert(key, step) == added);
        }
        else if (choice == 1)
        {
            CHECK(table.erase(key) == (expected.erase(key) == 1));
        }
        else
        {
            int* found = table.find(key);
            if (expected.count(key) == 0)
                CHECK(found == NULL);
            else
                CHECK((found != NULL && *found == expected[key]));
        }
        CHECK(table.size() == expected.size());
        if (step % 1000 == 0)
            CHECK(table.check_invariants());
    }
    CHECK(table.check_invariants());
}
