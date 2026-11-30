#pragma once
// FILE: stl_map.h
// STL version of avl_tree, built on std::map (a red-black tree). Same functions.
// Every key comparison std::map makes goes through compare, so it gets counted.

#include <cstddef>
#include <iterator>
#include <map>

#include "kit/counters.h"

namespace team
{
    template <class Key, class T>
    class stl_map
    {
    public:
        struct node
        {
            const Key key;
            T data;
            node* prev;
            node* next;

            node(const Key& entry) : key(entry), data(), prev(NULL), next(NULL) {}
        };

        // Starts an empty map.
        stl_map() : items(compare(&stats_)) {}

        // Copying is not allowed (the prev and next links would point into the other map).
        stl_map(const stl_map&) = delete;
        stl_map& operator=(const stl_map&) = delete;

        // Returns key's node, or NULL if key is not in the map.
        node* find(const Key& entry)
        {
            iterator spot = items.find(entry);
            if (spot == items.end())
                return NULL;
            return &spot->second;
        }

        // Adds key and returns its node. A key that is already there returns its existing node.
        node* insert(const Key& entry)
        {
            std::pair<iterator, bool> result = items.try_emplace(entry, entry);
            node* added = &result.first->second;
            if (!result.second)
                return added;
            KIT_COUNT(stats_, allocations);

            iterator after = std::next(result.first);
            if (result.first != items.begin())
                added->prev = &std::prev(result.first)->second;
            if (after != items.end())
                added->next = &after->second;
            if (added->prev != NULL)
                added->prev->next = added;
            if (added->next != NULL)
                added->next->prev = added;
            return added;
        }

        // Removes key. Returns false if key was not in the map.
        bool erase(const Key& entry)
        {
            iterator spot = items.find(entry);
            if (spot == items.end())
                return false;

            node* target = &spot->second;
            if (target->prev != NULL)
                target->prev->next = target->next;
            if (target->next != NULL)
                target->next->prev = target->prev;
            items.erase(spot);
            return true;
        }

        // Returns the node with the smallest key, or NULL if the map is empty.
        node* minimum()
        {
            if (items.empty())
                return NULL;
            return &items.begin()->second;
        }

        // Returns the node with the largest key, or NULL if the map is empty.
        node* maximum()
        {
            if (items.empty())
                return NULL;
            return &items.rbegin()->second;
        }

        // Returns the number of keys.
        std::size_t size() const { return items.size(); }

        // Returns true if the map has no keys.
        bool empty() const { return items.empty(); }

        // Removes every key.
        void clear() { items.clear(); }

        // Returns the counters.
        const kit::Counters& stats() const { return stats_; }

        // Sets every counter back to 0.
        void reset_stats() { stats_.reset(); }

        // Checks that the prev and next links visit every node in key order.
        bool check_invariants() const
        {
            std::size_t count = 0;
            const node* previous = NULL;
            for (const_iterator it = items.begin(); it != items.end(); ++it)
            {
                const node* cursor = &it->second;
                if (cursor->prev != previous)
                    return false;
                if (previous != NULL && (previous->next != cursor || !(previous->key < cursor->key)))
                    return false;
                previous = cursor;
                ++count;
            }
            return count == items.size() && (previous == NULL || previous->next == NULL);
        }

    private:
        // Compares two keys for std::map and counts it. Each comparison looks at one node.
        struct compare
        {
            kit::Counters* stats;

            compare(kit::Counters* counters) : stats(counters) {}

            bool operator()(const Key& a, const Key& b) const
            {
                KIT_COUNT(*stats, comparisons);
                KIT_COUNT(*stats, visits);
                return a < b;
            }
        };

        typedef typename std::map<Key, node, compare>::iterator iterator;
        typedef typename std::map<Key, node, compare>::const_iterator const_iterator;

        kit::Counters stats_;
        std::map<Key, node, compare> items;
    };
}
