#pragma once
// FILE: stl_queue.h
// STL version of dlist, built on std::vector.

#include <cassert>
#include <cstddef>
#include <vector>

#include "kit/counters.h"

namespace team
{
    template <class T>
    class stl_queue
    {
    public:
        typedef std::size_t handle;

        stl_queue()
        {
            head_index = 0;
            next_ticket = 0;
        }

        handle push_back(const T& entry)
        {
            if (items.size() == items.capacity())
            {
                KIT_COUNT(stats_, allocations);
                KIT_COUNT_N(stats_, moves, items.size());
            }
            items.push_back(slot{next_ticket, entry});
            ++next_ticket;
            return next_ticket - 1;
        }

        // Precondition: the queue isn't empty.
        T& front()
        {
            assert(!empty());
            return items[head_index].data;
        }

        // Precondition: target is the ticket of an entry still in the queue.
        void erase(handle target)
        {
            std::size_t i = head_index;
            KIT_COUNT(stats_, visits);
            while (items[i].ticket != target)
            {
                ++i;
                assert(i < items.size());
                KIT_COUNT(stats_, visits);
            }
            KIT_COUNT_N(stats_, moves, items.size() - i - 1);
            items.erase(items.begin() + i);
        }

        // Precondition: the queue isnt empty.
        void pop_front()
        {
            assert(!empty());
            KIT_COUNT(stats_, visits);
            ++head_index;

            if (head_index == items.size())
            {
                items.clear();
                head_index = 0;
            }
            else if (head_index * 2 > items.size())
            {
                KIT_COUNT_N(stats_, moves, items.size() - head_index);
                items.erase(items.begin(), items.begin() + head_index);
                head_index = 0;
            }
        }

        std::size_t size() const { return items.size() - head_index; }
        bool empty() const { return size() == 0; }

        void clear()
        {
            items.clear();
            head_index = 0;
        }

        const kit::Counters& stats() const { return stats_; }
        void reset_stats() { stats_.reset(); }

        bool check_invariants() const
        {
            if (head_index > items.size())
                return false;
            for (std::size_t i = head_index; i < items.size(); ++i)
            {
                if (items[i].ticket >= next_ticket)
                    return false;
                if (i > head_index && items[i - 1].ticket >= items[i].ticket)
                    return false;
            }
            return true;
        }

    private:
        struct slot
        {
            handle ticket;
            T data;
        };

        std::vector<slot> items;
        std::size_t head_index;
        handle next_ticket;
        kit::Counters stats_;
    };
}