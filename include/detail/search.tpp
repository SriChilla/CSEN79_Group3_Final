#pragma once

namespace team
{
    template <class Key, class T>
    typename avl_tree<Key, T>::node* avl_tree<Key, T>::find(const Key& entry)
    {
        node* cursor = root_ptr;
        while (cursor != NULL)
        {
            int result = compare(entry, cursor);
            if (result == 0)
                return cursor;
            if (result < 0)
                cursor = cursor->left;
            else
                cursor = cursor->right;
        }
        return NULL;
    }

    template <class Key, class T>
    int avl_tree<Key, T>::compare(const Key& entry, const node* cursor)
    {
        KIT_COUNT(stats_, visits);
        KIT_COUNT(stats_, comparisons);
        if (entry < cursor->key)
            return -1;
        KIT_COUNT(stats_, comparisons);
        if (cursor->key < entry)
            return 1;
        return 0;
    }

    template <class Key, class T>
    typename avl_tree<Key, T>::node* avl_tree<Key, T>::minimum() const
    { return head_ptr; }

    template <class Key, class T>
    typename avl_tree<Key, T>::node* avl_tree<Key, T>::maximum() const
    { return tail_ptr; }

    template <class Key, class T>
    std::size_t avl_tree<Key, T>::size() const
    { return many_nodes; }

    template <class Key, class T>
    bool avl_tree<Key, T>::empty() const
    { return many_nodes == 0; }

    template <class Key, class T>
    int avl_tree<Key, T>::height() const
    { return node_height(root_ptr); }
}
