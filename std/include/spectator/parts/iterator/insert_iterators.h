#ifndef SPECTATOR_INSERT_ITERATORS
#define SPECTATOR_INSERT_ITERATORS

#include "../memory/addressof.h"
#include "../utility/move_forward.h"
#include "iterator_traits.h"

namespace spectator {

// Iterators that add to a container when you write through them.
//
// An algorithm such as copy() writes its results with "*out = value; ++out;".
// With a normal iterator, that overwrites elements that already exist. These
// iterators turn the "= value" into a call to push_back() and friends. The *
// and the ++ have nothing to do, so they just return the iterator itself.

template<typename Container>
class back_insert_iterator : public iterator<output_iterator_tag, void, void, void, void> {
public:
    typedef Container container_type;

    explicit back_insert_iterator(Container &c) : container(spectator::addressof(c)) { }

    back_insert_iterator &operator=(const typename Container::value_type &value)
    {
        container->push_back(value);
        return *this;
    }

    back_insert_iterator &operator=(typename Container::value_type &&value)
    {
        container->push_back(spectator::move(value));
        return *this;
    }

    back_insert_iterator &operator*() { return *this; }
    back_insert_iterator &operator++() { return *this; }
    back_insert_iterator operator++(int) { return *this; }

protected:
    Container *container;
};

template<typename Container>
back_insert_iterator<Container> back_inserter(Container &c)
{ return back_insert_iterator<Container>(c); }

template<typename Container>
class front_insert_iterator : public iterator<output_iterator_tag, void, void, void, void> {
public:
    typedef Container container_type;

    explicit front_insert_iterator(Container &c) : container(spectator::addressof(c)) { }

    front_insert_iterator &operator=(const typename Container::value_type &value)
    {
        container->push_front(value);
        return *this;
    }

    front_insert_iterator &operator=(typename Container::value_type &&value)
    {
        container->push_front(spectator::move(value));
        return *this;
    }

    front_insert_iterator &operator*() { return *this; }
    front_insert_iterator &operator++() { return *this; }
    front_insert_iterator operator++(int) { return *this; }

protected:
    Container *container;
};

template<typename Container>
front_insert_iterator<Container> front_inserter(Container &c)
{ return front_insert_iterator<Container>(c); }

// Inserts at any position, and then steps past the new element. That way, the
// next one goes after it and the elements end up in the right order.
template<typename Container>
class insert_iterator : public iterator<output_iterator_tag, void, void, void, void> {
public:
    typedef Container container_type;

    insert_iterator(Container &c, typename Container::iterator position)
        : container(spectator::addressof(c)), iter(position) { }

    insert_iterator &operator=(const typename Container::value_type &value)
    {
        iter = container->insert(iter, value);
        ++iter;
        return *this;
    }

    insert_iterator &operator=(typename Container::value_type &&value)
    {
        iter = container->insert(iter, spectator::move(value));
        ++iter;
        return *this;
    }

    insert_iterator &operator*() { return *this; }
    insert_iterator &operator++() { return *this; }
    insert_iterator &operator++(int) { return *this; }

protected:
    Container *container;
    typename Container::iterator iter;
};

template<typename Container>
insert_iterator<Container> inserter(Container &c, typename Container::iterator position)
{ return insert_iterator<Container>(c, position); }

} // close namespace spectator

#endif
