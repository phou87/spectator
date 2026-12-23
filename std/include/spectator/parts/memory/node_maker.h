#ifndef SPECTATOR_NODE_MAKER
#define SPECTATOR_NODE_MAKER

#include <new>
#include "../utility/move_forward.h"
#include "addressof.h"
#include "allocator_traits.h"

namespace spectator {

// Creates and destroys nodes, for containers that keep each element in a small
// block of memory of its own: list, forward_list, and the sorted containers.
//
// A Node must have a member called "value", placed inside an unnamed union:
//
//     union { T value; };
//
// What is that union for? Normally, creating a Node would also create its
// value right away. The members of a union are not created automatically, so
// it allows us to leave that job to the allocator, as the standard demands.
template<typename Node, typename Alloc>
struct NodeMaker {
    typedef typename allocator_traits<Alloc>::template rebind_alloc<Node> NodeAlloc;
    typedef allocator_traits<NodeAlloc> NodeAllocTraits;

    template<typename... Args>
    static Node *create(NodeAlloc &alloc, Args &&... args)
    {
        Node *node = NodeAllocTraits::allocate(alloc, 1);
        ::new (static_cast<void *>(node)) Node;   // This does not create the value yet.
        try {
            NodeAllocTraits::construct(alloc, spectator::addressof(node->value),
                                       spectator::forward<Args>(args)...);
        } catch (...) {
            // The value's constructor failed. Give the memory back, and let
            // whoever called us deal with the exception.
            node->~Node();
            NodeAllocTraits::deallocate(alloc, node, 1);
            throw;
        }
        return node;
    }

    static void destroy(NodeAlloc &alloc, Node *node)
    {
        NodeAllocTraits::destroy(alloc, spectator::addressof(node->value));
        node->~Node();
        NodeAllocTraits::deallocate(alloc, node, 1);
    }
};

} // close namespace spectator

#endif
