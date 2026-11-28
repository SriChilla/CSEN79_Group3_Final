#pragma once

namespace team
{
    template <class Key, class T>
    int avl_tree<Key, T>::node_height(const node* cursor) const
    {
        if (cursor == NULL)
            return 0;
        return cursor->height;
    }

    template <class Key, class T>
    void avl_tree<Key, T>::update_height(node* cursor)
    {
        cursor->height = 1 + std::max(node_height(cursor->left),
                                      node_height(cursor->right));
    }

    template <class Key, class T>
    int avl_tree<Key, T>::balance_factor(const node* cursor) const
    {
        return node_height(cursor->left) - node_height(cursor->right);
    }

    template <class Key, class T>
    typename avl_tree<Key, T>::node* avl_tree<Key, T>::rotate_left(node* cursor)
    {
        node* new_root = cursor->right;
        cursor->right = new_root->left;
        new_root->left = cursor;
        update_height(cursor);
        update_height(new_root);
        KIT_COUNT_EXTRA(stats_, "rotations");
        KIT_COUNT_N(stats_, moves, 2);
        return new_root;
    }

    template <class Key, class T>
    typename avl_tree<Key, T>::node* avl_tree<Key, T>::rotate_right(node* cursor)
    {
        node* new_root = cursor->left;
        cursor->left = new_root->right;
        new_root->right = cursor;
        update_height(cursor);
        update_height(new_root);
        KIT_COUNT_EXTRA(stats_, "rotations");
        KIT_COUNT_N(stats_, moves, 2);
        return new_root;
    }

    template <class Key, class T>
    typename avl_tree<Key, T>::node* avl_tree<Key, T>::balance(node* cursor)
    {
        update_height(cursor);
        int factor = balance_factor(cursor);
        if (factor > 1)
        {
            if (balance_factor(cursor->left) < 0)
                cursor->left = rotate_left(cursor->left);
            return rotate_right(cursor);
        }
        if (factor < -1)
        {
            if (balance_factor(cursor->right) > 0)
                cursor->right = rotate_right(cursor->right);
            return rotate_left(cursor);
        }
        return cursor;
    }
}
