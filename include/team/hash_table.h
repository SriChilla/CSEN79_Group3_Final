#pragma once
// FILE: hash_table.h
// A hash table that uses chaining. Each bucket holds a singly linked list of nodes.
// The order book uses it to find a resting order from its ID.
// When there are more items than buckets, the number of buckets doubles.

#include <cstddef>
#include <functional>

#include "kit/counters.h"

namespace team
{
    template <class Key, class Value>
    class hash_table
    {
    public:
        struct node
        {
            Key key;
            Value value;
            node* next;
        };

        // Starts an empty table with 16 buckets.
        hash_table()
        {
            many_buckets = 16;
            buckets = new node*[many_buckets];
            KIT_COUNT(stats_, allocations);
            for (std::size_t i = 0; i < many_buckets; ++i)
                buckets[i] = NULL;
            many_items = 0;
        }

        // Frees every node and the bucket array.
        ~hash_table()
        {
            clear();
            delete[] buckets;
        }

        // Copying is not allowed (two tables would share the same nodes).
        hash_table(const hash_table&) = delete;
        hash_table& operator=(const hash_table&) = delete;

        // Adds key with value. Returns false and changes nothing if key is already in the table.
        bool insert(const Key& key, const Value& value)
        {
            if (find(key) != NULL)
                return false;

            if (many_items + 1 > many_buckets)
                rehash(many_buckets * 2);

            std::size_t i = index_of(key);
            buckets[i] = new node{key, value, buckets[i]};
            KIT_COUNT(stats_, allocations);
            KIT_COUNT(stats_, moves);
            ++many_items;
            return true;
        }

        // Returns a pointer to key's value, or NULL if key is not in the table.
        Value* find(const Key& key)
        {
            for (node* cursor = buckets[index_of(key)]; cursor != NULL; cursor = cursor->next)
            {
                KIT_COUNT(stats_, visits);
                KIT_COUNT(stats_, comparisons);
                if (cursor->key == key)
                    return &cursor->value;
            }
            return NULL;
        }

        // Removes key. Returns false if key was not in the table.
        bool erase(const Key& key)
        {
            std::size_t i = index_of(key);
            node* previous = NULL;
            for (node* cursor = buckets[i]; cursor != NULL; cursor = cursor->next)
            {
                KIT_COUNT(stats_, visits);
                KIT_COUNT(stats_, comparisons);
                if (cursor->key == key)
                {
                    if (previous == NULL)
                        buckets[i] = cursor->next;
                    else
                        previous->next = cursor->next;
                    KIT_COUNT(stats_, moves);
                    delete cursor;
                    --many_items;
                    return true;
                }
                previous = cursor;
            }
            return false;
        }

        // Returns the number of items.
        std::size_t size() const { return many_items; }

        // Returns true if the table has no items.
        bool empty() const { return many_items == 0; }

        // Returns the number of buckets.
        std::size_t bucket_count() const { return many_buckets; }

        // Removes every item. The buckets are kept, so the table can be used again.
        void clear()
        {
            for (std::size_t i = 0; i < many_buckets; ++i)
            {
                while (buckets[i] != NULL)
                {
                    node* remove_ptr = buckets[i];
                    buckets[i] = remove_ptr->next;
                    delete remove_ptr;
                }
            }
            many_items = 0;
        }

        // Returns the counters.
        const kit::Counters& stats() const { return stats_; }

        // Sets every counter back to 0.
        void reset_stats() { stats_.reset(); }

        // Checks that every node is in the right bucket, no key is there twice,
        // the item count is correct and there are no more items than buckets.
        bool check_invariants() const
        {
            if (buckets == NULL || many_buckets == 0 || many_items > many_buckets)
                return false;

            std::size_t count = 0;
            for (std::size_t i = 0; i < many_buckets; ++i)
            {
                for (const node* cursor = buckets[i]; cursor != NULL; cursor = cursor->next)
                {
                    if (index_of(cursor->key) != i)
                        return false;
                    for (const node* other = cursor->next; other != NULL; other = other->next)
                        if (other->key == cursor->key)
                            return false;
                    ++count;
                }
            }
            return count == many_items;
        }

    private:
        // Returns the bucket that key belongs in.
        std::size_t index_of(const Key& key) const
        {
            return std::hash<Key>()(key) % many_buckets;
        }

        // Moves every node into a new array with new_count buckets.
        void rehash(std::size_t new_count)
        {
            node** new_buckets = new node*[new_count];
            KIT_COUNT(stats_, allocations);
            KIT_COUNT_EXTRA(stats_, "rehashes");
            for (std::size_t i = 0; i < new_count; ++i)
                new_buckets[i] = NULL;

            std::size_t old_count = many_buckets;
            many_buckets = new_count;
            for (std::size_t i = 0; i < old_count; ++i)
            {
                while (buckets[i] != NULL)
                {
                    node* moving = buckets[i];
                    buckets[i] = moving->next;
                    std::size_t j = index_of(moving->key);
                    moving->next = new_buckets[j];
                    new_buckets[j] = moving;
                    KIT_COUNT(stats_, moves);
                }
            }
            delete[] buckets;
            buckets = new_buckets;
        }

        node** buckets;
        std::size_t many_buckets;
        std::size_t many_items;
        kit::Counters stats_;
    };
}
