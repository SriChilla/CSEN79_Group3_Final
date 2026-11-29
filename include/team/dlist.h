#pragma once

#include <cassert>
#include <cstddef>

#include "kit/counters.h"

namespace team
{
    template <class T>
    class dlist
    {
    public:
        struct node
        {
            T data;
            node* prev;
            node* next;
        };

        typedef node* handle;

        // Starts an empty list.
        dlist()
        {
            head_ptr = NULL;
            tail_ptr = NULL;
            many_nodes = 0;
        }

        // Frees every node.
        ~dlist()
        {
            clear();
        }

        // Copying is not allowed (two lists would share the same nodes).
        dlist(const dlist&) = delete;
        dlist& operator=(const dlist&) = delete;

        // Adds entry at the back and returns its node.
        node* push_back(const T& entry)
        {
            node* new_node = new node{entry, tail_ptr, NULL};
            KIT_COUNT(stats_, allocations);
            KIT_COUNT(stats_, moves);

            if (tail_ptr == NULL)
                head_ptr = new_node;
            else
                tail_ptr->next = new_node;
            tail_ptr = new_node;
            ++many_nodes;
            return new_node;
        }

        // Returns the oldest entry. Precondition: the list isn't empty.
        T& front()
        {
            assert(!empty());
            return head_ptr->data;
        }

        // Removes target and returns a copy of its data. Precondition: target is in the list.
        T erase(node* target)
        {
            assert(target != NULL);
            KIT_COUNT(stats_, visits);
            KIT_COUNT(stats_, moves);

            if (target->prev == NULL)
                head_ptr = target->next;
            else
                target->prev->next = target->next;

            if (target->next == NULL)
                tail_ptr = target->prev;
            else
                target->next->prev = target->prev;

            T removed = target->data;
            delete target;
            --many_nodes;
            return removed;
        }

        // Removes the oldest entry. Precondition: the list isn't empty.
        void pop_front()
        {
            assert(!empty());
            erase(head_ptr);
        }

        // Returns the number of nodes.
        std::size_t size() const { return many_nodes; }

        // Returns true if the list has no nodes.
        bool empty() const { return many_nodes == 0; }

        // Removes every node.
        void clear()
        {
            while (!empty())
                pop_front();
        }

        // Returns the counters.
        const kit::Counters& stats() const { return stats_; }

        // Sets every counter back to 0.
        void reset_stats() { stats_.reset(); }

        // Checks that every link and the node count are correct.
        bool check_invariants() const
        {
            std::size_t count = 0;
            const node* previous = NULL;
            for (const node* cursor = head_ptr; cursor != NULL; cursor = cursor->next)
            {
                if (cursor->prev != previous)
                    return false;
                previous = cursor;
                ++count;
            }
            return previous == tail_ptr && count == many_nodes;
        }

    private:
        node* head_ptr;
        node* tail_ptr;
        std::size_t many_nodes;
        kit::Counters stats_;
    };
}