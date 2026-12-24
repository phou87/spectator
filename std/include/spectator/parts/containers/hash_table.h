#ifndef SPECTATOR_HASH_TABLE
#define SPECTATOR_HASH_TABLE

#include "../../list"
#include "../../vector"
#include "../algorithm/shuffling.h"
#include "../basic_types.h"
#include "../iterator/moving_iterators.h"
#include "../memory/allocator.h"
#include "../memory/allocator_traits.h"
#include "../utility/move_forward.h"
#include "../utility/pair.h"
#include "../utility/swap.h"
#include "key_of_value.h"

// The inside of unordered_set, unordered_map, and their "multi" versions.
//
// A hash function turns a key into a number, and that number picks a "bucket".
// To find a key, you only have to look in one bucket.
//
// The elements are in one list, in which each bucket is a group of neighbours:
//
//     elements_:   [ Ada ] [ Bob ] [ Eve ] [ Kim ] [ Zoe ]
//
//     buckets_:    bucket 0: starts at Ada, has 3 elements
//                  bucket 1: empty
//                  bucket 2: starts at Kim, has 1 element
//                  bucket 3: starts at Zoe, has 1 element
//
// When the buckets get too full, we make more of them and divide the elements
// again. That is called rehashing.

namespace spectator {

inline bool isPrime(size_t number)
{
    if (number < 2) return false;
    for (size_t divisor = 2; divisor <= number / divisor; ++divisor)
        if (number % divisor == 0)
            return false;
    return true;
}

// A prime number of buckets spreads the elements well, even if the hashes have a
// pattern. With 100 buckets, 100, 200 and 300 would all end up in bucket 0.
inline size_t nextPrime(size_t number)
{
    while (!isPrime(number)) ++number;
    return number;
}

template<typename Value, typename KeyOfValue, typename Hash, typename Equal, typename Alloc,
         bool AreElementsConst>
class HashTable {
private:
    typedef allocator_traits<Alloc> AllocTraits;
    typedef list<Value, Alloc> ElementList;
    typedef typename ElementList::iterator ElementIterator;

    struct Bucket {
        ElementIterator first;   // Only means something if count is not 0.
        size_t count;

        Bucket() : first(), count(0) { }
    };

    typedef vector<Bucket, typename AllocTraits::template rebind_alloc<Bucket>> BucketList;

public:
    typedef typename KeyOfValue::Key key_type;
    typedef Value value_type;
    typedef Hash hasher;
    typedef Equal key_equal;
    typedef Alloc allocator_type;
    typedef typename AllocTraits::size_type size_type;
    typedef typename AllocTraits::difference_type difference_type;
    typedef Value &reference;
    typedef const Value &const_reference;
    typedef typename AllocTraits::pointer pointer;
    typedef typename AllocTraits::const_pointer const_pointer;

    // You cannot change a key, because it would then be in the wrong bucket.
    typedef ListIterator<Value, AreElementsConst> iterator;
    typedef ListIterator<Value, true> const_iterator;
    typedef iterator local_iterator;
    typedef const_iterator const_local_iterator;

    // ---- Iterators ----

    iterator begin() noexcept { return toIterator(elements_.begin()); }
    iterator end() noexcept { return toIterator(elements_.end()); }
    const_iterator begin() const noexcept { return elements_.begin(); }
    const_iterator end() const noexcept { return elements_.end(); }
    const_iterator cbegin() const noexcept { return begin(); }
    const_iterator cend() const noexcept { return end(); }

    // ---- Size and settings ----

    size_type size() const noexcept { return elements_.size(); }
    size_type max_size() const noexcept { return elements_.max_size(); }
    bool empty() const noexcept { return elements_.empty(); }

    allocator_type get_allocator() const noexcept { return elements_.get_allocator(); }
    hasher hash_function() const { return hash_; }
    key_equal key_eq() const { return isEqual_; }

    // ---- Finding ----

    // Returns end() if there is no element with this key.
    iterator find(const key_type &key) { return toIterator(findElement(key)); }
    const_iterator find(const key_type &key) const { return findElement(key); }

    // Elements with equal keys are always next to each other.
    pair<iterator, iterator> equal_range(const key_type &key)
    {
        const_iterator first = findElement(key);
        return pair<iterator, iterator>(toIterator(first), toIterator(endOfEqual(first, key)));
    }

    pair<const_iterator, const_iterator> equal_range(const key_type &key) const
    {
        const_iterator first = findElement(key);
        return pair<const_iterator, const_iterator>(first, endOfEqual(first, key));
    }

    size_type count(const key_type &key) const
    {
        pair<const_iterator, const_iterator> range = equal_range(key);
        return spectator::distance(range.first, range.second);
    }

    // ---- Removing ----

    // Returns the position after the element that was removed.
    iterator erase(const_iterator position)
    {
        Bucket &bucket = buckets_[bucketOf(KeyOfValue::get(*position))];
        if (position == bucket.first) ++bucket.first;
        --bucket.count;
        return toIterator(elements_.erase(position));
    }

    iterator erase(const_iterator first, const_iterator last)
    {
        while (first != last)
            first = erase(first);
        return toIterator(last);
    }

    // Returns how many there were.
    size_type erase(const key_type &key)
    {
        const size_type oldSize = size();
        pair<const_iterator, const_iterator> range =
            static_cast<const HashTable &>(*this).equal_range(key);
        erase(range.first, range.second);
        return oldSize - size();
    }

    void clear() noexcept
    {
        elements_.clear();
        for (Bucket &bucket : buckets_)
            bucket = Bucket();
    }

    void swap(HashTable &other)
    {
        using spectator::swap;
        swap(hash_, other.hash_);
        swap(isEqual_, other.isEqual_);
        swap(maxLoadFactor_, other.maxLoadFactor_);
        elements_.swap(other.elements_);
        buckets_.swap(other.buckets_);
    }

    // ---- Buckets ----

    size_type bucket_count() const noexcept { return buckets_.size(); }
    size_type max_bucket_count() const noexcept { return buckets_.max_size(); }
    size_type bucket_size(size_type index) const { return buckets_[index].count; }
    size_type bucket(const key_type &key) const { return bucketOf(key); }

    local_iterator begin(size_type index) { return toIterator(bucketBegin(index)); }
    local_iterator end(size_type index) { return toIterator(bucketEnd(index)); }
    const_local_iterator begin(size_type index) const { return bucketBegin(index); }
    const_local_iterator end(size_type index) const { return bucketEnd(index); }
    const_local_iterator cbegin(size_type index) const { return bucketBegin(index); }
    const_local_iterator cend(size_type index) const { return bucketEnd(index); }

    // The average number of elements in a bucket, and the most that we allow.
    float load_factor() const noexcept
    { return buckets_.empty() ? 0 : static_cast<float>(size()) / buckets_.size(); }

    float max_load_factor() const noexcept { return maxLoadFactor_; }
    void max_load_factor(float factor) { maxLoadFactor_ = factor; }

    // Changes the number of buckets to at least this many.
    void rehash(size_type count)
    {
        const size_type needed = bucketsNeededFor(size());
        divideOverBuckets(nextPrime(count > needed ? count : needed));
    }

    // Makes enough buckets for this many elements.
    void reserve(size_type elementCount)
    { rehash(bucketsNeededFor(elementCount)); }

protected:
    // ---- Creating and assigning ----

    HashTable(size_type bucketCount, const Hash &hash, const Equal &isEqual, const Alloc &alloc)
        : hash_(hash), isEqual_(isEqual), maxLoadFactor_(1),
          elements_(alloc), buckets_(typename BucketList::allocator_type(alloc))
    { rehash(bucketCount); }

    // The copied list has new nodes, so the buckets have to be made again.
    HashTable(const HashTable &other)
        : HashTable(other,
                    AllocTraits::select_on_container_copy_construction(other.get_allocator())) { }

    HashTable(const HashTable &other, const Alloc &alloc)
        : hash_(other.hash_), isEqual_(other.isEqual_), maxLoadFactor_(other.maxLoadFactor_),
          elements_(other.elements_, alloc),
          buckets_(typename BucketList::allocator_type(alloc))
    { divideOverBuckets(other.buckets_.size()); }

    HashTable(HashTable &&other)
        : hash_(other.hash_), isEqual_(other.isEqual_), maxLoadFactor_(other.maxLoadFactor_),
          elements_(spectator::move(other.elements_)),
          buckets_(spectator::move(other.buckets_)) { }

    HashTable(HashTable &&other, const Alloc &alloc)
        : hash_(other.hash_), isEqual_(other.isEqual_), maxLoadFactor_(other.maxLoadFactor_),
          elements_(spectator::move(other.elements_), alloc),
          buckets_(typename BucketList::allocator_type(alloc))
    {
        divideOverBuckets(other.buckets_.size());
        other.buckets_.clear();
    }

    HashTable &operator=(const HashTable &other)
    {
        if (this == &other) return *this;

        clear();
        hash_ = other.hash_;
        isEqual_ = other.isEqual_;
        maxLoadFactor_ = other.maxLoadFactor_;
        elements_ = other.elements_;
        divideOverBuckets(other.buckets_.size());
        return *this;
    }

    HashTable &operator=(HashTable &&other)
    {
        if (this == &other) return *this;

        clear();
        hash_ = other.hash_;
        isEqual_ = other.isEqual_;
        maxLoadFactor_ = other.maxLoadFactor_;

        const size_type bucketCount = other.buckets_.size();
        const bool canTakeNodes =
            AllocTraits::propagate_on_container_move_assignment::value ||
            elements_.get_allocator() == other.elements_.get_allocator();

        elements_ = spectator::move(other.elements_);
        buckets_ = spectator::move(other.buckets_);
        other.buckets_.clear();
        // If the list had to create new nodes, then the buckets are wrong now.
        if (!canTakeNodes) divideOverBuckets(bucketCount);
        return *this;
    }

    // ---- Inserting ----
    //
    // To know its key, we first create the element in a list of its own. We then
    // move the node over, or let that list destroy it.

    // For unordered_set and unordered_map. Also returns whether it was added.
    template<typename... Args>
    pair<iterator, bool> emplaceUnique(Args &&... args)
    {
        ElementList added(elements_.get_allocator());
        added.emplace_front(spectator::forward<Args>(args)...);

        const_iterator found = findElement(KeyOfValue::get(added.front()));
        if (found != elements_.end())
            return pair<iterator, bool>(toIterator(found), false);
        return pair<iterator, bool>(takeElement(added, found), true);
    }

    // For the "multi" versions.
    template<typename... Args>
    iterator emplaceEqual(Args &&... args)
    {
        ElementList added(elements_.get_allocator());
        added.emplace_front(spectator::forward<Args>(args)...);
        return takeElement(added, findElement(KeyOfValue::get(added.front())));
    }

private:
    // Removes the const. We only do that for someone whose table is not const.
    static iterator toIterator(const_iterator it) { return iterator(it.node()); }

    size_type bucketOf(const key_type &key) const
    { return hash_(key) % buckets_.size(); }

    const_iterator bucketBegin(size_type index) const
    { return buckets_[index].count == 0 ? elements_.end() : const_iterator(buckets_[index].first); }

    const_iterator bucketEnd(size_type index) const
    { return spectator::next(bucketBegin(index), buckets_[index].count); }

    size_type bucketsNeededFor(size_type elementCount) const
    { return static_cast<size_type>(elementCount / maxLoadFactor_) + 1; }

    const_iterator findElement(const key_type &key) const
    {
        if (empty()) return elements_.end();

        const Bucket &bucket = buckets_[bucketOf(key)];
        const_iterator it = bucket.first;
        for (size_type i = 0; i < bucket.count; ++i, ++it)
            if (isEqual_(KeyOfValue::get(*it), key))
                return it;
        return elements_.end();
    }

    const_iterator endOfEqual(const_iterator it, const key_type &key) const
    {
        while (it != elements_.end() && isEqual_(KeyOfValue::get(*it), key))
            ++it;
        return it;
    }

    // Takes the only element of another list, and puts it before "equal", which is
    // an element with the same key, or end() if there is none.
    iterator takeElement(ElementList &added, const_iterator equal)
    {
        // Make room for twice as many elements, so that we rarely have to.
        if (bucketsNeededFor(size() + 1) > buckets_.size()) reserve(2 * (size() + 1));

        const_iterator element = added.begin();
        Bucket &bucket = buckets_[bucketOf(KeyOfValue::get(*element))];
        placeInBucket(bucket, equal, added, element);
        return toIterator(element);
    }

    void placeInBucket(Bucket &bucket, const_iterator equal,
                       ElementList &from, const_iterator element) noexcept
    {
        const_iterator position = equal;
        if (position == elements_.end())
            position = bucket.count == 0 ? elements_.begin() : bucket.first;

        const bool isNewFirst = bucket.count == 0 || position == bucket.first;
        elements_.splice(position, from, element);
        if (isNewFirst) bucket.first = ElementIterator(element.node());
        ++bucket.count;
    }

    // Makes this many new buckets, and puts every element in the right one.
    void divideOverBuckets(size_type count)
    {
        buckets_ = BucketList(count, Bucket(), buckets_.get_allocator());

        // From back to front, so that equal elements stay together and in order.
        ElementList old(elements_.get_allocator());
        old.splice(old.end(), elements_);
        while (!old.empty()) {
            const_iterator last = --old.end();
            Bucket &bucket = buckets_[bucketOf(KeyOfValue::get(*last))];
            placeInBucket(bucket, elements_.end(), old, last);
        }
    }

    Hash hash_;
    Equal isEqual_;
    float maxLoadFactor_;
    ElementList elements_;
    BucketList buckets_;
};

// Equal if they have the same elements, in any order. We compare the elements
// key by key.
template<typename V, typename K, typename H, typename E, typename A, bool C>
bool operator==(const HashTable<V, K, H, E, A, C> &a, const HashTable<V, K, H, E, A, C> &b)
{
    typedef typename HashTable<V, K, H, E, A, C>::const_iterator Iterator;
    if (a.size() != b.size()) return false;

    for (Iterator it = a.begin(); it != a.end(); ) {
        pair<Iterator, Iterator> inA = a.equal_range(K::get(*it));
        pair<Iterator, Iterator> inB = b.equal_range(K::get(*it));
        if (spectator::distance(inA.first, inA.second) !=
            spectator::distance(inB.first, inB.second))
            return false;
        if (!spectator::is_permutation(inA.first, inA.second, inB.first)) return false;
        it = inA.second;
    }
    return true;
}

template<typename V, typename K, typename H, typename E, typename A, bool C>
bool operator!=(const HashTable<V, K, H, E, A, C> &a, const HashTable<V, K, H, E, A, C> &b)
{ return !(a == b); }

} // close namespace spectator

#endif
