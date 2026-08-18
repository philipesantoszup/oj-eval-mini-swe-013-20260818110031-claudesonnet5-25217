/**
* implement a container like std::map
*/
#ifndef SJTU_MAP_HPP
#define SJTU_MAP_HPP

// only for std::less<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

template<
   class Key,
   class T,
   class Compare = std::less <Key>
   > class map {
  public:
   typedef pair<const Key, T> value_type;

  private:
   struct Node {
       Node *parent;
       Node *left;
       Node *right;
       bool red;
       alignas(value_type) unsigned char storage[sizeof(value_type)];
       Node() : parent(nullptr), left(nullptr), right(nullptr), red(true) {}
       value_type *valptr() { return reinterpret_cast<value_type *>(storage); }
       const value_type *valptr() const { return reinterpret_cast<const value_type *>(storage); }
   };

   Node *header;
   size_t sz;
   Compare cmp;

   static bool is_red(Node *n) { return n != nullptr && n->red; }

   static Node *minimum(Node *x) {
       while (x->left != nullptr) x = x->left;
       return x;
   }

   static Node *maximum(Node *x) {
       while (x->right != nullptr) x = x->right;
       return x;
   }

   static Node *increment(Node *x) {
       if (x->right != nullptr) {
           x = x->right;
           while (x->left != nullptr) x = x->left;
       } else {
           Node *y = x->parent;
           while (x == y->right) {
               x = y;
               y = y->parent;
           }
           if (x->right != y) x = y;
       }
       return x;
   }

   static Node *decrement(Node *x) {
       if (x->red && x->parent->parent == x) {
           x = x->right;
       } else if (x->left != nullptr) {
           Node *y = x->left;
           while (y->right != nullptr) y = y->right;
           x = y;
       } else {
           Node *y = x->parent;
           while (x == y->left) {
               x = y;
               y = y->parent;
           }
           x = y;
       }
       return x;
   }

   void rotate_left(Node *x) {
       Node *y = x->right;
       x->right = y->left;
       if (y->left != nullptr) y->left->parent = x;
       y->parent = x->parent;
       if (x->parent == header) header->parent = y;
       else if (x == x->parent->left) x->parent->left = y;
       else x->parent->right = y;
       y->left = x;
       x->parent = y;
   }

   void rotate_right(Node *x) {
       Node *y = x->left;
       x->left = y->right;
       if (y->right != nullptr) y->right->parent = x;
       y->parent = x->parent;
       if (x->parent == header) header->parent = y;
       else if (x == x->parent->right) x->parent->right = y;
       else x->parent->left = y;
       y->right = x;
       x->parent = y;
   }

   void insert_fixup(Node *z) {
       while (z->parent != header && z->parent->red) {
           Node *p = z->parent;
           Node *g = p->parent;
           if (p == g->left) {
               Node *u = g->right;
               if (is_red(u)) {
                   p->red = false;
                   u->red = false;
                   g->red = true;
                   z = g;
               } else {
                   if (z == p->right) {
                       z = p;
                       rotate_left(z);
                       p = z->parent;
                   }
                   p->red = false;
                   g->red = true;
                   rotate_right(g);
                   break;
               }
           } else {
               Node *u = g->left;
               if (is_red(u)) {
                   p->red = false;
                   u->red = false;
                   g->red = true;
                   z = g;
               } else {
                   if (z == p->left) {
                       z = p;
                       rotate_right(z);
                       p = z->parent;
                   }
                   p->red = false;
                   g->red = true;
                   rotate_left(g);
                   break;
               }
           }
       }
       header->parent->red = false;
   }

   void erase_fixup(Node *x, Node *x_parent) {
       while (x != header->parent && !is_red(x)) {
           if (x == x_parent->left) {
               Node *w = x_parent->right;
               if (is_red(w)) {
                   w->red = false;
                   x_parent->red = true;
                   rotate_left(x_parent);
                   w = x_parent->right;
               }
               if (!is_red(w->left) && !is_red(w->right)) {
                   w->red = true;
                   x = x_parent;
                   x_parent = x_parent->parent;
               } else {
                   if (!is_red(w->right)) {
                       if (w->left) w->left->red = false;
                       w->red = true;
                       rotate_right(w);
                       w = x_parent->right;
                   }
                   w->red = x_parent->red;
                   x_parent->red = false;
                   if (w->right) w->right->red = false;
                   rotate_left(x_parent);
                   break;
               }
           } else {
               Node *w = x_parent->left;
               if (is_red(w)) {
                   w->red = false;
                   x_parent->red = true;
                   rotate_right(x_parent);
                   w = x_parent->left;
               }
               if (!is_red(w->left) && !is_red(w->right)) {
                   w->red = true;
                   x = x_parent;
                   x_parent = x_parent->parent;
               } else {
                   if (!is_red(w->left)) {
                       if (w->right) w->right->red = false;
                       w->red = true;
                       rotate_left(w);
                       w = x_parent->left;
                   }
                   w->red = x_parent->red;
                   x_parent->red = false;
                   if (w->left) w->left->red = false;
                   rotate_right(x_parent);
                   break;
               }
           }
       }
       if (x) x->red = false;
   }

   void erase_node(Node *z) {
       Node *y = z;
       Node *x = nullptr;
       Node *x_parent = nullptr;
       if (y->left == nullptr) {
           x = y->right;
       } else if (y->right == nullptr) {
           x = y->left;
       } else {
           y = y->right;
           while (y->left != nullptr) y = y->left;
           x = y->right;
       }
       if (y != z) {
           z->left->parent = y;
           y->left = z->left;
           if (y != z->right) {
               x_parent = y->parent;
               if (x) x->parent = y->parent;
               y->parent->left = x;
               y->right = z->right;
               z->right->parent = y;
           } else {
               x_parent = y;
           }
           if (header->parent == z) header->parent = y;
           else if (z->parent->left == z) z->parent->left = y;
           else z->parent->right = y;
           y->parent = z->parent;
           bool tmp = y->red;
           y->red = z->red;
           z->red = tmp;
           y = z;
       } else {
           x_parent = y->parent;
           if (x) x->parent = y->parent;
           if (header->parent == z) header->parent = x;
           else if (z->parent->left == z) z->parent->left = x;
           else z->parent->right = x;
           if (header->left == z)
               header->left = (z->right == nullptr ? z->parent : minimum(x));
           if (header->right == z)
               header->right = (z->left == nullptr ? z->parent : maximum(x));
       }
       if (!y->red) {
           erase_fixup(x, x_parent);
       }
       y->valptr()->~value_type();
       delete y;
       --sz;
   }

   Node *clone_subtree(Node *src, Node *parent) {
       if (src == nullptr) return nullptr;
       Node *n = new Node();
       new (n->valptr()) value_type(*src->valptr());
       n->red = src->red;
       n->parent = parent;
       n->left = clone_subtree(src->left, n);
       n->right = clone_subtree(src->right, n);
       return n;
   }

   void destroy_subtree(Node *n) {
       if (n == nullptr) return;
       destroy_subtree(n->left);
       destroy_subtree(n->right);
       n->valptr()->~value_type();
       delete n;
   }

   Node *find_node(const Key &key) const {
       Node *cur = header->parent;
       while (cur != nullptr) {
           if (cmp(key, cur->valptr()->first)) cur = cur->left;
           else if (cmp(cur->valptr()->first, key)) cur = cur->right;
           else return cur;
       }
       return header;
   }

  public:
   class const_iterator;
   class iterator {
       friend class map;
       friend class const_iterator;
      private:
       Node *node;
       const map *owner;
      public:
       iterator() : node(nullptr), owner(nullptr) {}

       iterator(Node *n, const map *o) : node(n), owner(o) {}

       iterator(const iterator &other) : node(other.node), owner(other.owner) {}

       iterator operator++(int) {
           if (owner == nullptr || node == owner->header) throw invalid_iterator();
           iterator tmp = *this;
           node = map::increment(node);
           return tmp;
       }

       iterator &operator++() {
           if (owner == nullptr || node == owner->header) throw invalid_iterator();
           node = map::increment(node);
           return *this;
       }

       iterator operator--(int) {
           if (owner == nullptr || node == owner->header->left) throw invalid_iterator();
           iterator tmp = *this;
           node = map::decrement(node);
           return tmp;
       }

       iterator &operator--() {
           if (owner == nullptr || node == owner->header->left) throw invalid_iterator();
           node = map::decrement(node);
           return *this;
       }

       value_type &operator*() const {
           if (owner == nullptr || node == owner->header || node == nullptr) throw invalid_iterator();
           return *node->valptr();
       }

       bool operator==(const iterator &rhs) const { return node == rhs.node; }

       bool operator==(const const_iterator &rhs) const { return node == rhs.node; }

       bool operator!=(const iterator &rhs) const { return node != rhs.node; }

       bool operator!=(const const_iterator &rhs) const { return node != rhs.node; }

       value_type *operator->() const noexcept { return node->valptr(); }
   };

   class const_iterator {
       friend class map;
       friend class iterator;
      private:
       Node *node;
       const map *owner;
      public:
       const_iterator() : node(nullptr), owner(nullptr) {}

       const_iterator(Node *n, const map *o) : node(n), owner(o) {}

       const_iterator(const const_iterator &other) : node(other.node), owner(other.owner) {}

       const_iterator(const iterator &other) : node(other.node), owner(other.owner) {}

       const_iterator operator++(int) {
           if (owner == nullptr || node == owner->header) throw invalid_iterator();
           const_iterator tmp = *this;
           node = map::increment(node);
           return tmp;
       }

       const_iterator &operator++() {
           if (owner == nullptr || node == owner->header) throw invalid_iterator();
           node = map::increment(node);
           return *this;
       }

       const_iterator operator--(int) {
           if (owner == nullptr || node == owner->header->left) throw invalid_iterator();
           const_iterator tmp = *this;
           node = map::decrement(node);
           return tmp;
       }

       const_iterator &operator--() {
           if (owner == nullptr || node == owner->header->left) throw invalid_iterator();
           node = map::decrement(node);
           return *this;
       }

       const value_type &operator*() const {
           if (owner == nullptr || node == owner->header || node == nullptr) throw invalid_iterator();
           return *node->valptr();
       }

       bool operator==(const iterator &rhs) const { return node == rhs.node; }

       bool operator==(const const_iterator &rhs) const { return node == rhs.node; }

       bool operator!=(const iterator &rhs) const { return node != rhs.node; }

       bool operator!=(const const_iterator &rhs) const { return node != rhs.node; }

       const value_type *operator->() const noexcept { return node->valptr(); }
   };

   map() : header(new Node()), sz(0) {
       header->red = true;
       header->parent = nullptr;
       header->left = header;
       header->right = header;
   }

   map(const map &other) : header(new Node()), sz(other.sz), cmp(other.cmp) {
       header->red = true;
       if (other.header->parent != nullptr) {
           header->parent = clone_subtree(other.header->parent, header);
           header->left = minimum(header->parent);
           header->right = maximum(header->parent);
       } else {
           header->parent = nullptr;
           header->left = header;
           header->right = header;
       }
   }

   map &operator=(const map &other) {
       if (this == &other) return *this;
       destroy_subtree(header->parent);
       cmp = other.cmp;
       if (other.header->parent != nullptr) {
           header->parent = clone_subtree(other.header->parent, header);
           header->left = minimum(header->parent);
           header->right = maximum(header->parent);
       } else {
           header->parent = nullptr;
           header->left = header;
           header->right = header;
       }
       sz = other.sz;
       return *this;
   }

   ~map() {
       destroy_subtree(header->parent);
       delete header;
   }

   T &at(const Key &key) {
       Node *n = find_node(key);
       if (n == header) throw index_out_of_bound();
       return n->valptr()->second;
   }

   const T &at(const Key &key) const {
       Node *n = find_node(key);
       if (n == header) throw index_out_of_bound();
       return n->valptr()->second;
   }

   T &operator[](const Key &key) {
       Node *n = find_node(key);
       if (n != header) return n->valptr()->second;
       return insert(value_type(key, T())).first->second;
   }

   const T &operator[](const Key &key) const {
       Node *n = find_node(key);
       if (n == header) throw index_out_of_bound();
       return n->valptr()->second;
   }

   iterator begin() { return iterator(header->left, this); }

   const_iterator cbegin() const { return const_iterator(header->left, this); }

   iterator end() { return iterator(header, this); }

   const_iterator cend() const { return const_iterator(header, this); }

   bool empty() const { return sz == 0; }

   size_t size() const { return sz; }

   void clear() {
       destroy_subtree(header->parent);
       header->parent = nullptr;
       header->left = header;
       header->right = header;
       sz = 0;
   }

   pair<iterator, bool> insert(const value_type &value) {
       Node *cur = header->parent;
       Node *parent = header;
       bool leftChild = true;
       while (cur != nullptr) {
           parent = cur;
           if (cmp(value.first, cur->valptr()->first)) {
               cur = cur->left;
               leftChild = true;
           } else if (cmp(cur->valptr()->first, value.first)) {
               cur = cur->right;
               leftChild = false;
           } else {
               return pair<iterator, bool>(iterator(cur, this), false);
           }
       }
       Node *node = new Node();
       new (node->valptr()) value_type(value);
       node->parent = parent;
       node->left = nullptr;
       node->right = nullptr;
       node->red = true;
       if (parent == header) {
           header->parent = node;
           header->left = node;
           header->right = node;
       } else if (leftChild) {
           parent->left = node;
           if (parent == header->left) header->left = node;
       } else {
           parent->right = node;
           if (parent == header->right) header->right = node;
       }
       insert_fixup(node);
       ++sz;
       return pair<iterator, bool>(iterator(node, this), true);
   }

   void erase(iterator pos) {
       if (pos.owner != this || pos.node == header || pos.node == nullptr) {
           throw invalid_iterator();
       }
       erase_node(pos.node);
   }

   size_t count(const Key &key) const {
       return find_node(key) == header ? 0 : 1;
   }

   iterator find(const Key &key) {
       Node *n = find_node(key);
       return iterator(n, this);
   }

   const_iterator find(const Key &key) const {
       Node *n = find_node(key);
       return const_iterator(n, this);
   }
};

}

#endif
