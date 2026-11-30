#pragma once
// FILE: stl_hash_table.h
// STL version of hash_table, built on std::unordered_map. Same functions.
// The STL hides its chains, so visits and comparisons are estimated as the
// number of items in the bucket the key falls in.

#include <cstddef>
#include <unordered_map>
#include <utility>

#include "kit/counters.h"

namespace team
{
    template <class Key, class Value>
    class stl_hash_table
    {
    public:
        // Starts an empty table.
        stl_hash_table() {}

        // Adds key with value. Returns false and changes nothing if key is already in the table.
        bool insert(const Key& key, const Value& value)
        {
            if (find(key) != NULL)
                return false;

            std::size_t old_count = table.bucket_count();
            table.insert(std::make_pair(key, value));
            KIT_COUNT(stats_, allocations);
            KIT_COUNT(stats_, moves);
            if (table.bucket_count() != old_count)
            {
                KIT_COUNT_EXTRA(stats_, "rehashes");
                KIT_COUNT_N(stats_, moves, table.size() - 1);
            }
            return true;
        }

        // Returns a pointer to key's value, or NULL if key is not in the table.
        Value* find(const Key& key)
        {
            count_bucket(key);
            typename std::unordered_map<Key, Value>::iterator found = table.find(key);
            if (found == table.end())
                return NULL;
            return &found->second;
        }

        // Removes key. Returns false if key was not in the table.
        bool erase(const Key& key)
        {
            count_bucket(key);
            if (table.erase(key) == 0)
                return false;
            KIT_COUNT(stats_, moves);
            return true;
        }

        // Returns the number of items.
        std::size_t size() const { return table.size(); }

        // Returns true if the table has no items.
        bool empty() const { return table.empty(); }

        // Returns the number of buckets.
        std::size_t bucket_count() const { return table.bucket_count(); }

        // Removes every item.
        void clear() { table.clear(); }

        // Returns the counters.
        const kit::Counters& stats() const { return stats_; }

        // Sets every counter back to 0.
        void reset_stats() { stats_.reset(); }

        // Checks that walking the table finds size() items, each in its own bucket.
        bool check_invariants() const
        {
            std::size_t count = 0;
            typename std::unordered_map<Key, Value>::const_iterator it;
            for (it = table.begin(); it != table.end(); ++it)
            {
                if (table.bucket(it->first) >= table.bucket_count())
                    return false;
                ++count;
            }
            return count == table.size() && table.load_factor() <= table.max_load_factor();
        }

    private:
        // Counts the items in key's bucket as visited and compared.
        void count_bucket(const Key& key)
        {
            // An empty unordered_map can have 0 buckets, and bucket() would then divide by 0.
            if (table.bucket_count() == 0)
                return;
            std::size_t in_bucket = table.bucket_size(table.bucket(key));
            KIT_COUNT_N(stats_, visits, in_bucket);
            KIT_COUNT_N(stats_, comparisons, in_bucket);
        }

        std::unordered_map<Key, Value> table;
        kit::Counters stats_;
    };
}
