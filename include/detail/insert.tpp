#pragma once

namespace team
{
    template <class Key, class T>
    typename avl_tree<Key, T>::node* avl_tree<Key, T>::insert(const Key& entry)
    {
        node* target = NULL;
        root_ptr = insert_node(root_ptr, entry, NULL, NULL, target);
        return target;
    }

    template <class Key, class T>
    typename avl_tree<Key, T>::node* avl_tree<Key, T>::insert_node(node* cursor, const Key& entry, node* previous,
                          node* next, node*& target)
    {
        if (cursor == NULL)
        {
            target = new node(entry);
            KIT_COUNT(stats_, allocations);
            target->prev = previous;
            target->next = next;
            if (previous == NULL)
                head_ptr = target;
            else
                previous->next = target;
            if (next == NULL)
                tail_ptr = target;
            else
                next->prev = target;
            ++many_nodes;
            return target;
        }

        int result = compare(entry, cursor);
        if (result < 0)
            cursor->left = insert_node(cursor->left, entry, previous, cursor, target);
        else if (result > 0)
            cursor->right = insert_node(cursor->right, entry, cursor, next, target);
        else
        {
            target = cursor;
            return cursor;
        }
        return balance(cursor);
    }
}
