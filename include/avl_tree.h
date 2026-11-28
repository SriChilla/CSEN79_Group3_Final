#pragma once

#include <algorithm>
#include <cstddef>

#include "kit/counters.h"

namespace team
{
    template <class Key, class T>
    class avl_tree
    {
    public:
        struct node
        {
            const Key key;
            T data;
            node* left;
            node* right;
            node* prev;
            node* next;
            int height;

            node(const Key& entry) : key(entry), data(), left(NULL),
                right(NULL), prev(NULL), next(NULL), height(1) {}
        };

        avl_tree();

        ~avl_tree();

        avl_tree(const avl_tree&) = delete;
        avl_tree& operator=(const avl_tree&) = delete;

        node* find(const Key& entry);

        // A duplicate price uses the existing node and order list.
        node* insert(const Key& entry);

        bool erase(const Key& entry);

        node* minimum() const;
        node* maximum() const;
        std::size_t size() const;
        bool empty() const;
        int height() const;

        void clear();

        const kit::Counters& stats() const;
        void reset_stats();

        bool check_invariants() const;

    private:
        node* root_ptr;
        node* head_ptr;
        node* tail_ptr;
        std::size_t many_nodes;
        kit::Counters stats_;

        int node_height(const node* cursor) const;

        void update_height(node* cursor);

        int balance_factor(const node* cursor) const;

        int compare(const Key& entry, const node* cursor);

        node* rotate_left(node* cursor);

        node* rotate_right(node* cursor);

        node* balance(node* cursor);

        node* insert_node(node* cursor, const Key& entry, node* previous,
                                  node* next, node*& target);

        // Remove the smallest node from a subtree without deleting it.
        node* detach_min(node* cursor, node*& target);

        node* erase_node(node* cursor, const Key& entry, bool& removed);

        // Return -1 if the tree or its sorted links are incorrect.
        int check_node(const node* cursor, const node*& previous,
                               std::size_t& count) const;
    };
}

// Template definitions must be visible to every translation unit.
#include "detail/lifecycle.tpp"
#include "detail/search.tpp"
#include "detail/insert.tpp"
#include "detail/erase.tpp"
#include "detail/balance.tpp"
#include "detail/validation.tpp"
