#pragma once

namespace team
{
    template <class Key, class T>
    bool avl_tree<Key, T>::erase(const Key& entry)
    {
        bool removed = false;
        root_ptr = erase_node(root_ptr, entry, removed);
        return removed;
    }

    template <class Key, class T>
    typename avl_tree<Key, T>::node* avl_tree<Key, T>::detach_min(node* cursor, node*& target)
    {
        KIT_COUNT(stats_, visits);
        if (cursor->left == NULL)
        {
            target = cursor;
            return cursor->right;
        }
        cursor->left = detach_min(cursor->left, target);
        return balance(cursor);
    }

    template <class Key, class T>
    typename avl_tree<Key, T>::node* avl_tree<Key, T>::erase_node(node* cursor, const Key& entry, bool& removed)
    {
        if (cursor == NULL)
            return NULL;
        int result = compare(entry, cursor);
        if (result < 0)
            cursor->left = erase_node(cursor->left, entry, removed);
        else if (result > 0)
            cursor->right = erase_node(cursor->right, entry, removed);
        else
        {
            // Unlink this price from the sorted chain.
            if (cursor->prev == NULL)
                head_ptr = cursor->next;
            else
                cursor->prev->next = cursor->next;
            if (cursor->next == NULL)
                tail_ptr = cursor->prev;
            else
                cursor->next->prev = cursor->prev;

            node* left = cursor->left;
            node* right = cursor->right;
            delete cursor;
            --many_nodes;
            removed = true;
            if (left == NULL)
                return right;
            if (right == NULL)
                return left;

            // Move the successor node, not its order list.
            node* successor = NULL;
            right = detach_min(right, successor);
            successor->left = left;
            successor->right = right;
            cursor = successor;
        }
        return balance(cursor);
    }
}
