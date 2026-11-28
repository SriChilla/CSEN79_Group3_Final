#pragma once

namespace team
{
    template <class Key, class T>
    avl_tree<Key, T>::avl_tree()
    {
        root_ptr = NULL;
        head_ptr = NULL;
        tail_ptr = NULL;
        many_nodes = 0;
    }

    template <class Key, class T>
    avl_tree<Key, T>::~avl_tree()
    {
        clear();
    }

    template <class Key, class T>
    void avl_tree<Key, T>::clear()
    {
        while (head_ptr != NULL)
        {
            node* target = head_ptr;
            head_ptr = head_ptr->next;
            KIT_COUNT(stats_, visits);
            delete target;
        }
        root_ptr = NULL;
        tail_ptr = NULL;
        many_nodes = 0;
    }
}
