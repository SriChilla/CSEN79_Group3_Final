#pragma once

namespace team
{
    template <class Key, class T>
    const kit::Counters& avl_tree<Key, T>::stats() const
    { return stats_; }

    template <class Key, class T>
    void avl_tree<Key, T>::reset_stats()
    { stats_.reset(); }

    template <class Key, class T>
    bool avl_tree<Key, T>::check_invariants() const
    {
        std::size_t count = 0;
        const node* previous = NULL;
        int result = check_node(root_ptr, previous, count);
        return result >= 0 && previous == tail_ptr && count == many_nodes
            && (tail_ptr == NULL || tail_ptr->next == NULL)
            && (root_ptr != NULL || head_ptr == NULL);
    }

    template <class Key, class T>
    int avl_tree<Key, T>::check_node(const node* cursor, const node*& previous,
                       std::size_t& count) const
    {
        if (cursor == NULL)
            return 0;
        int left = check_node(cursor->left, previous, count);
        if (left < 0 || cursor->prev != previous)
            return -1;
        if (previous == NULL)
        {
            if (cursor != head_ptr)
                return -1;
        }
        else if (!(previous->key < cursor->key) || previous->next != cursor)
            return -1;
        previous = cursor;
        ++count;
        int right = check_node(cursor->right, previous, count);
        if (right < 0 || left - right > 1 || right - left > 1)
            return -1;
        if (cursor->height != 1 + std::max(left, right))
            return -1;
        return cursor->height;
    }
}
