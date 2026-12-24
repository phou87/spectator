#ifndef SPECTATOR_NODE_MAKER
#define SPECTATOR_NODE_MAKER

#include <new>
#include "../utility/move_forward.h"
#include "addressof.h"
#include "allocator_traits.h"
#include "unique_ptr.h"

namespace spectator {

// Creates and destroys nodes, for list, forward_list and the sorted containers.
//
// The value of a Node is in a union: "union { T value; };". C++ does not create
// the members of a union by itself, so the allocator can do it.
template<typename Node, typename Alloc>
struct NodeMaker {
    typedef typename allocator_traits<Alloc>::template rebind_alloc<Node> NodeAlloc;
    typedef allocator_traits<NodeAlloc> NodeAllocTraits;

    // Owns a node until it is in a container, in case something throws.
    struct Destroyer {
        NodeAlloc &alloc;
        void operator()(Node *node) const { destroy(alloc, node); }
    };

    typedef unique_ptr<Node, Destroyer> Owner;

    template<typename... Args>
    static Owner create(NodeAlloc &alloc, Args &&... args)
    {
        Node *node = NodeAllocTraits::allocate(alloc, 1);
        ::new (static_cast<void *>(node)) Node;   // Does not create the value.
        try {
            NodeAllocTraits::construct(alloc, spectator::addressof(node->value),
                                       spectator::forward<Args>(args)...);
        } catch (...) {
            node->~Node();
            NodeAllocTraits::deallocate(alloc, node, 1);
            throw;
        }
        return Owner(node, Destroyer{alloc});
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
