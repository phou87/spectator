#ifndef SPECTATOR_SORTED_TREE
#define SPECTATOR_SORTED_TREE

#include "../../initializer_list"
#include "../algorithm/compare_ranges.h"
#include "../basic_types.h"
#include "../iterator/iterator_traits.h"
#include "../iterator/moving_iterators.h"
#include "../iterator/reverse_iterator.h"
#include "../memory/addressof.h"
#include "../memory/allocator.h"
#include "../memory/allocator_traits.h"
#include "../memory/node_maker.h"
#include "../type_traits/logic.h"
#include "../type_traits/supported_operations.h"
#include "../utility/move_forward.h"
#include "../utility/pair.h"
#include "../utility/swap.h"
#include "key_of_value.h"

// The inside of set, map, multiset and multimap: a sorted binary tree.
//
// Everything on the left of a node comes before it, and everything on the right
// comes after it:
//
//                    [ 50 ]                 height 3
//                   /      \.
//              [ 30 ]      [ 70 ]           height 2
//             /      \           \.
//         [ 20 ]    [ 40 ]      [ 90 ]      height 1
//
// To find 40: it is less than 50, so go left. It is more than 30, so go right.
//
// Adding 1, 2, 3, 4, ... would make one long line, which is slow to search. So in
// every node, we keep the heights of both sides within 1 of each other. This is
// called an AVL tree. (Real libraries mostly use a red-black tree, which is harder
// to follow.)

namespace spectator {

struct TreeNodeBase {
    TreeNodeBase *parent;
    TreeNodeBase *left;
    TreeNodeBase *right;
    int height;

    TreeNodeBase() : parent(nullptr), left(nullptr), right(nullptr), height(1) { }
};

template<typename Value>
struct TreeNode : public TreeNodeBase {
    union { Value value; };   // See node_maker.h for the union.

    TreeNode() { }
    ~TreeNode() { }
};

// ---- Walking through a tree in sorted order ----

inline TreeNodeBase *leftmostNode(TreeNodeBase *node)
{
    while (node->left != nullptr) node = node->left;
    return node;
}

inline TreeNodeBase *rightmostNode(TreeNodeBase *node)
{
    while (node->right != nullptr) node = node->right;
    return node;
}

inline TreeNodeBase *nextNode(TreeNodeBase *node)
{
    if (node->right != nullptr) return leftmostNode(node->right);

    // Go up until we come from the left. That parent is the first one after us.
    while (node == node->parent->right) node = node->parent;
    return node->parent;
}

inline TreeNodeBase *previousNode(TreeNodeBase *node)
{
    if (node->left != nullptr) return rightmostNode(node->left);

    while (node == node->parent->left) node = node->parent;
    return node->parent;
}

// ---- Keeping it balanced ----

inline int heightOf(const TreeNodeBase *node)
{ return node == nullptr ? 0 : node->height; }

inline void updateHeight(TreeNodeBase *node)
{
    const int left = heightOf(node->left);
    const int right = heightOf(node->right);
    node->height = 1 + (left > right ? left : right);
}

// Puts another node (or null) in the place of this one.
inline void replaceNode(TreeNodeBase *node, TreeNodeBase *replacement)
{
    TreeNodeBase *parent = node->parent;
    if (parent->left == node) parent->left = replacement;
    else parent->right = replacement;
    if (replacement != nullptr) replacement->parent = parent;
}

// Makes the right child the new top. The order stays A x B y C:
//
//         x                    y
//        / \                  / \.
//       A   y      --->      x   C
//          / \              / \.
//         B   C            A   B
inline TreeNodeBase *rotateLeft(TreeNodeBase *x)
{
    TreeNodeBase *y = x->right;
    replaceNode(x, y);
    x->right = y->left;
    if (x->right != nullptr) x->right->parent = x;
    y->left = x;
    x->parent = y;
    updateHeight(x);
    updateHeight(y);
    return y;
}

// The mirror image of rotateLeft.
inline TreeNodeBase *rotateRight(TreeNodeBase *x)
{
    TreeNodeBase *y = x->left;
    replaceNode(x, y);
    x->left = y->right;
    if (x->left != nullptr) x->left->parent = x;
    y->right = x;
    x->parent = y;
    updateHeight(x);
    updateHeight(y);
    return y;
}

// Fixes one node, and returns the node that is now on top.
inline TreeNodeBase *balanceNode(TreeNodeBase *node)
{
    const int difference = heightOf(node->left) - heightOf(node->right);

    if (difference > 1) {
        // If the inside of the left child is the highest, first bring that height
        // to the outside. Otherwise, rotating would not help.
        if (heightOf(node->left->left) < heightOf(node->left->right)) rotateLeft(node->left);
        return rotateRight(node);
    }
    if (difference < -1) {
        if (heightOf(node->right->right) < heightOf(node->right->left)) rotateRight(node->right);
        return rotateLeft(node);
    }
    updateHeight(node);
    return node;
}

// Fixes this node and everything above it, up to the header.
inline void balanceUpwards(TreeNodeBase *node)
{
    while (node->parent != nullptr)
        node = balanceNode(node)->parent;
}

// Adds a new node right before "position".
inline void insertNodeBefore(TreeNodeBase *position, TreeNodeBase *node)
{
    if (position->left == nullptr) {
        position->left = node;
        node->parent = position;
    } else {
        // That place is taken, but the last node on that side has a free right side.
        TreeNodeBase *previous = rightmostNode(position->left);
        previous->right = node;
        node->parent = previous;
    }

    balanceUpwards(node->parent);
}

// Takes a node out of the tree.
inline void removeNode(TreeNodeBase *node)
{
    TreeNodeBase *lowestChanged;

    if (node->left == nullptr || node->right == nullptr) {
        // With at most one child, that child takes its place.
        lowestChanged = node->parent;
        replaceNode(node, node->left != nullptr ? node->left : node->right);
    } else {
        // With two children, the next node takes its place. That one never has a
        // left child, so it is easy to take away.
        TreeNodeBase *next = leftmostNode(node->right);
        lowestChanged = next->parent == node ? next : next->parent;
        replaceNode(next, next->right);

        replaceNode(node, next);
        next->left = node->left;
        next->left->parent = next;
        next->right = node->right;
        if (next->right != nullptr) next->right->parent = next;
    }

    balanceUpwards(lowestChanged);
}

// ---- Iterators ----

template<typename Value, bool IsConst>
class TreeIterator {
public:
    typedef bidirectional_iterator_tag iterator_category;
    typedef Value value_type;
    typedef ptrdiff_t difference_type;
    typedef typename conditional<IsConst, const Value *, Value *>::type pointer;
    typedef typename conditional<IsConst, const Value &, Value &>::type reference;

    TreeIterator() : node_(nullptr) { }
    explicit TreeIterator(TreeNodeBase *node) : node_(node) { }

    // An iterator converts to a const_iterator.
    operator TreeIterator<Value, true>() const { return TreeIterator<Value, true>(node_); }

    reference operator*() const { return static_cast<TreeNode<Value> *>(node_)->value; }
    pointer operator->() const { return spectator::addressof(**this); }

    TreeIterator &operator++() { node_ = nextNode(node_); return *this; }
    TreeIterator &operator--() { node_ = previousNode(node_); return *this; }
    TreeIterator operator++(int) { TreeIterator old = *this; ++*this; return old; }
    TreeIterator operator--(int) { TreeIterator old = *this; --*this; return old; }

    TreeNodeBase *node() const { return node_; }

private:
    TreeNodeBase *node_;
};

template<typename Value, bool A, bool B>
bool operator==(const TreeIterator<Value, A> &a, const TreeIterator<Value, B> &b)
{ return a.node() == b.node(); }

template<typename Value, bool A, bool B>
bool operator!=(const TreeIterator<Value, A> &a, const TreeIterator<Value, B> &b)
{ return a.node() != b.node(); }

// ---- The container itself ----
//
// Has everything that set, map, multiset and multimap have in common.
//
// "header_" is an extra node without a value, with the whole tree on its left
// side. So it comes after all of the elements, and that is where end() points.
template<typename Value, typename KeyOfValue, typename Compare, typename Alloc,
         bool AreElementsConst>
class SortedTree {
private:
    typedef allocator_traits<Alloc> AllocTraits;
    typedef TreeNode<Value> Node;
    typedef NodeMaker<Node, Alloc> Maker;
    typedef typename Maker::NodeAlloc NodeAlloc;
    typedef typename Maker::NodeAllocTraits NodeAllocTraits;

public:
    typedef typename KeyOfValue::Key key_type;
    typedef Value value_type;
    typedef Compare key_compare;
    typedef Alloc allocator_type;
    typedef typename AllocTraits::size_type size_type;
    typedef typename AllocTraits::difference_type difference_type;
    typedef Value &reference;
    typedef const Value &const_reference;
    typedef typename AllocTraits::pointer pointer;
    typedef typename AllocTraits::const_pointer const_pointer;

    // You cannot change a key, because it would then be in the wrong place.
    typedef TreeIterator<Value, AreElementsConst> iterator;
    typedef TreeIterator<Value, true> const_iterator;
    typedef spectator::reverse_iterator<iterator> reverse_iterator;
    typedef spectator::reverse_iterator<const_iterator> const_reverse_iterator;

    // ---- Iterators ----

    iterator begin() noexcept { return iterator(first_); }
    iterator end() noexcept { return iterator(header()); }
    const_iterator begin() const noexcept { return const_iterator(first_); }
    const_iterator end() const noexcept { return const_iterator(header()); }
    const_iterator cbegin() const noexcept { return begin(); }
    const_iterator cend() const noexcept { return end(); }

    reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }
    reverse_iterator rend() noexcept { return reverse_iterator(begin()); }
    const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(end()); }
    const_reverse_iterator rend() const noexcept { return const_reverse_iterator(begin()); }
    const_reverse_iterator crbegin() const noexcept { return rbegin(); }
    const_reverse_iterator crend() const noexcept { return rend(); }

    // ---- Size and settings ----

    size_type size() const noexcept { return size_; }
    size_type max_size() const noexcept { return NodeAllocTraits::max_size(alloc_); }
    bool empty() const noexcept { return size_ == 0; }

    allocator_type get_allocator() const noexcept { return Alloc(alloc_); }
    key_compare key_comp() const { return isLess_; }

    // ---- Finding ----

    // The first element whose key is not less than this one.
    iterator lower_bound(const key_type &key) { return iterator(findLowerBound(key)); }
    const_iterator lower_bound(const key_type &key) const
    { return const_iterator(findLowerBound(key)); }

    // The first element whose key is greater than this one.
    iterator upper_bound(const key_type &key) { return iterator(findUpperBound(key)); }
    const_iterator upper_bound(const key_type &key) const
    { return const_iterator(findUpperBound(key)); }

    // All elements with this key.
    pair<iterator, iterator> equal_range(const key_type &key)
    { return pair<iterator, iterator>(lower_bound(key), upper_bound(key)); }

    pair<const_iterator, const_iterator> equal_range(const key_type &key) const
    { return pair<const_iterator, const_iterator>(lower_bound(key), upper_bound(key)); }

    // Returns end() if there is no element with this key.
    iterator find(const key_type &key) { return iterator(findNode(key)); }
    const_iterator find(const key_type &key) const { return const_iterator(findNode(key)); }

    size_type count(const key_type &key) const
    { return spectator::distance(lower_bound(key), upper_bound(key)); }

    // ---- Removing ----

    // Returns the position after the element that was removed.
    iterator erase(const_iterator position)
    {
        TreeNodeBase *node = position.node();
        TreeNodeBase *next = nextNode(node);
        if (node == first_) first_ = next;
        removeNode(node);
        Maker::destroy(alloc_, static_cast<Node *>(node));
        --size_;
        return iterator(next);
    }

    iterator erase(const_iterator first, const_iterator last)
    {
        while (first != last)
            first = erase(first);
        return iterator(last.node());
    }

    // Returns how many there were.
    size_type erase(const key_type &key)
    {
        const size_type oldSize = size_;
        const_iterator first = lower_bound(key);
        const_iterator last = upper_bound(key);
        erase(first, last);
        return oldSize - size_;
    }

    void clear() noexcept
    {
        destroySubtree(header_.left);
        header_.left = nullptr;
        first_ = header();
        size_ = 0;
    }

    void swap(SortedTree &other)
    {
        if (this == &other) return;

        using spectator::swap;
        swapAllocators(alloc_, other.alloc_,
                       typename NodeAllocTraits::propagate_on_container_swap());
        swap(isLess_, other.isLess_);
        swapNodes(other);
    }

protected:
    // ---- Creating and assigning ----

    SortedTree(const Compare &isLess, const Alloc &alloc)
        : isLess_(isLess), alloc_(alloc), header_(), first_(&header_), size_(0) { }

    SortedTree(const SortedTree &other)
        : SortedTree(other.isLess_,
                     AllocTraits::select_on_container_copy_construction(other.get_allocator()))
    { copyNodesFrom(other); }

    SortedTree(const SortedTree &other, const Alloc &alloc) : SortedTree(other.isLess_, alloc)
    { copyNodesFrom(other); }

    SortedTree(SortedTree &&other)
    noexcept(is_nothrow_copy_constructible<Compare>::value)
        : SortedTree(other.isLess_, other.get_allocator())
    { swapNodes(other); }

    SortedTree(SortedTree &&other, const Alloc &alloc) : SortedTree(other.isLess_, alloc)
    {
        if (alloc_ == other.alloc_) swapNodes(other);
        else moveElementsFrom(other);
    }

    ~SortedTree() { clear(); }

    SortedTree &operator=(const SortedTree &other)
    {
        if (this == &other) return *this;

        clear();
        copyAllocator(alloc_, other.alloc_,
                      typename NodeAllocTraits::propagate_on_container_copy_assignment());
        isLess_ = other.isLess_;
        SortedTree copy(other, get_allocator());
        swapNodes(copy);
        return *this;
    }

    SortedTree &operator=(SortedTree &&other)
    noexcept(NodeAllocTraits::propagate_on_container_move_assignment::value &&
             is_nothrow_copy_assignable<Compare>::value)
    {
        if (this == &other) return *this;

        typedef typename NodeAllocTraits::propagate_on_container_move_assignment Propagate;
        clear();
        isLess_ = other.isLess_;
        if (Propagate::value || alloc_ == other.alloc_) {
            moveAllocator(alloc_, other.alloc_, Propagate());
            swapNodes(other);
        } else {
            moveElementsFrom(other);
        }
        return *this;
    }

    // ---- Inserting ----
    //
    // We have to create the element first, to know its key.

    // For set and map. Also returns whether the element was added.
    template<typename... Args>
    pair<iterator, bool> emplaceUnique(Args &&... args)
    {
        typename Maker::Owner node = Maker::create(alloc_, spectator::forward<Args>(args)...);
        const key_type &key = keyOf(node.get());
        TreeNodeBase *position = findLowerBound(key);
        if (hasKey(position, key))
            return pair<iterator, bool>(iterator(position), false);
        return pair<iterator, bool>(addBefore(position, node.release()), true);
    }

    // For multiset and multimap. Among equal elements, it goes as close to the
    // hint as possible.
    template<typename... Args>
    iterator emplaceEqual(const_iterator hint, Args &&... args)
    {
        typename Maker::Owner node = Maker::create(alloc_, spectator::forward<Args>(args)...);
        TreeNodeBase *position = findNear(hint, keyOf(node.get()));
        return addBefore(position, node.release());
    }

private:
    // Does the lower bound of this key really have the key?
    bool hasKey(TreeNodeBase *position, const key_type &key) const
    { return position != header() && !isLess_(key, keyOf(position)); }

    static const key_type &keyOf(const TreeNodeBase *node)
    { return KeyOfValue::get(static_cast<const Node *>(node)->value); }

    // Even a const_iterator has to be able to change the links around it.
    TreeNodeBase *header() const noexcept
    { return const_cast<TreeNodeBase *>(&header_); }

    TreeNodeBase *findLowerBound(const key_type &key) const
    {
        // "result" is the best answer so far. To the left of it could be a better one.
        TreeNodeBase *result = header();
        TreeNodeBase *node = header_.left;
        while (node != nullptr) {
            if (isLess_(keyOf(node), key)) {
                node = node->right;
            } else {
                result = node;
                node = node->left;
            }
        }
        return result;
    }

    TreeNodeBase *findUpperBound(const key_type &key) const
    {
        TreeNodeBase *result = header();
        TreeNodeBase *node = header_.left;
        while (node != nullptr) {
            if (isLess_(key, keyOf(node))) {
                result = node;
                node = node->left;
            } else {
                node = node->right;
            }
        }
        return result;
    }

    TreeNodeBase *findNode(const key_type &key) const
    {
        TreeNodeBase *node = findLowerBound(key);
        return hasKey(node, key) ? node : header();
    }

    // Where should this key go, close to the hint?
    TreeNodeBase *findNear(const_iterator hint, const key_type &key) const
    {
        if (hint != end() && isLess_(keyOf(hint.node()), key))
            return findLowerBound(key);   // After the hint.
        if (hint != begin() && isLess_(key, keyOf(previousNode(hint.node()))))
            return findUpperBound(key);   // Before the hint.
        return hint.node();
    }

    iterator addBefore(TreeNodeBase *position, TreeNodeBase *node) noexcept
    {
        insertNodeBefore(position, node);
        if (position == first_) first_ = node;
        ++size_;
        return iterator(node);
    }

    // ---- Whole trees ----
    //
    // A tree is a node with a smaller tree on each side, so these call themselves
    // once for each side.

    void destroySubtree(TreeNodeBase *node) noexcept
    {
        if (node == nullptr) return;
        destroySubtree(node->left);
        destroySubtree(node->right);
        Maker::destroy(alloc_, static_cast<Node *>(node));
    }

    // Copies a tree, and hangs the copy at "place", which is a pointer in the
    // parent. Attaching each node right away lets clear() find it later.
    void copySubtree(const TreeNodeBase *from, TreeNodeBase *parent, TreeNodeBase *&place)
    {
        if (from == nullptr) return;
        Node *node = Maker::create(alloc_, static_cast<const Node *>(from)->value).release();
        node->parent = parent;
        node->height = from->height;
        place = node;
        copySubtree(from->left, node, node->left);
        copySubtree(from->right, node, node->right);
    }

    void copyNodesFrom(const SortedTree &other)
    {
        copySubtree(other.header_.left, header(), header_.left);
        first_ = leftmostNode(header());
        size_ = other.size_;
    }

    void moveElementsFrom(SortedTree &other)
    {
        for (TreeNodeBase *node = other.first_; node != other.header(); node = nextNode(node))
            emplaceEqual(end(), spectator::move(static_cast<Node *>(node)->value));
        other.clear();
    }

    void swapNodes(SortedTree &other) noexcept
    {
        spectator::swap(header_.left, other.header_.left);
        spectator::swap(first_, other.first_);
        spectator::swap(size_, other.size_);
        // The nodes at the top have to point to their new header.
        attachToHeader();
        other.attachToHeader();
    }

    void attachToHeader() noexcept
    {
        if (header_.left != nullptr) header_.left->parent = header();
        else first_ = header();
    }

    Compare isLess_;
    NodeAlloc alloc_;
    TreeNodeBase header_;
    TreeNodeBase *first_;   // The smallest element.
    size_type size_;
};

// ---- Comparing ----

template<typename V, typename K, typename C, typename A, bool E>
bool operator==(const SortedTree<V, K, C, A, E> &a, const SortedTree<V, K, C, A, E> &b)
{ return a.size() == b.size() && spectator::equal(a.begin(), a.end(), b.begin()); }

template<typename V, typename K, typename C, typename A, bool E>
bool operator<(const SortedTree<V, K, C, A, E> &a, const SortedTree<V, K, C, A, E> &b)
{ return spectator::lexicographical_compare(a.begin(), a.end(), b.begin(), b.end()); }

template<typename V, typename K, typename C, typename A, bool E>
bool operator!=(const SortedTree<V, K, C, A, E> &a, const SortedTree<V, K, C, A, E> &b)
{ return !(a == b); }

template<typename V, typename K, typename C, typename A, bool E>
bool operator>(const SortedTree<V, K, C, A, E> &a, const SortedTree<V, K, C, A, E> &b)
{ return b < a; }

template<typename V, typename K, typename C, typename A, bool E>
bool operator<=(const SortedTree<V, K, C, A, E> &a, const SortedTree<V, K, C, A, E> &b)
{ return !(b < a); }

template<typename V, typename K, typename C, typename A, bool E>
bool operator>=(const SortedTree<V, K, C, A, E> &a, const SortedTree<V, K, C, A, E> &b)
{ return !(a < b); }

} // close namespace spectator

#endif
