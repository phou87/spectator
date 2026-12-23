#ifndef SPECTATOR_SHARED_PTR
#define SPECTATOR_SHARED_PTR

#include <exception>
#include <new>
#include <typeinfo>
#include "../basic_types.h"
#include "../functional/hash.h"
#include "../functional/reference_wrapper.h"
#include "../type_traits/logic.h"
#include "../type_traits/other_transformations.h"
#include "../type_traits/type_relationships.h"
#include "../utility/move_forward.h"
#include "../utility/swap.h"
#include "addressof.h"
#include "allocator.h"
#include "allocator_traits.h"
#include "unique_ptr.h"

// Pointers that share an object. The last owner to go away deletes it.
//
// How do they know who is the last? Next to the object there is a "control
// block", which has the number of owners in it. All owners point to the same
// one:
//
//     shared_ptr A ---+---> [ control block: owners 2, observers 1 ]
//     shared_ptr B ---+                       |
//     weak_ptr C   ---+                       v
//                                        [ object ]
//
// A weak_ptr is an observer. It does not keep the object alive, but it can tell
// you if the object is still there. For that it needs the control block. So the
// object goes away with the last owner, but the control block stays until the
// last observer is gone as well.
//
// Warning: the counting here is not safe if several threads share an object.
// Real standard libraries use atomic counters for this, but we do not have
// those in this library.

namespace spectator {

// Thrown if you make a shared_ptr from a weak_ptr whose object is gone.
class bad_weak_ptr : public ::std::exception {
public:
    const char *what() const noexcept override { return "bad_weak_ptr"; }
};

// ---- The control block ----

class ControlBlock {
public:
    ControlBlock() : owners_(1), observers_(1) { }
    virtual ~ControlBlock() { }

    void addOwner() noexcept { ++owners_; }
    void addObserver() noexcept { ++observers_; }

    void removeOwner() noexcept
    {
        --owners_;
        if (owners_ == 0) {
            destroyObject();
            removeObserver();
        }
    }

    // All of the owners together count as one observer. So this only gets to 0
    // if there are no owners and no observers left.
    void removeObserver() noexcept
    {
        --observers_;
        if (observers_ == 0) destroyBlock();
    }

    long owners() const noexcept { return owners_; }

    // Returns the deleter, if it has this type. Otherwise, returns null.
    virtual void *deleter(const ::std::type_info &) noexcept { return nullptr; }

private:
    // How to do this depends on how the object was created.
    virtual void destroyObject() noexcept = 0;
    virtual void destroyBlock() noexcept = 0;

    long owners_;
    long observers_;
};

// Gets memory for one Block from an allocator, and builds it there.
template<typename Block, typename Alloc, typename... Args>
Block *createBlock(const Alloc &alloc, Args &&... args)
{
    typedef typename allocator_traits<Alloc>::template rebind_alloc<Block> BlockAlloc;
    BlockAlloc blockAlloc(alloc);
    Block *block = allocator_traits<BlockAlloc>::allocate(blockAlloc, 1);
    try {
        ::new (static_cast<void *>(block)) Block(alloc, spectator::forward<Args>(args)...);
    } catch (...) {
        allocator_traits<BlockAlloc>::deallocate(blockAlloc, block, 1);
        throw;
    }
    return block;
}

template<typename Block, typename Alloc>
void releaseBlock(Block *block, const Alloc &alloc) noexcept
{
    typedef typename allocator_traits<Alloc>::template rebind_alloc<Block> BlockAlloc;
    BlockAlloc blockAlloc(alloc);
    block->~Block();
    allocator_traits<BlockAlloc>::deallocate(blockAlloc, block, 1);
}

// For an object that already existed. We have a pointer to it, and a deleter.
template<typename Pointer, typename Deleter, typename Alloc>
class ControlBlockWithPointer : public ControlBlock {
public:
    ControlBlockWithPointer(const Alloc &alloc, Pointer pointer, Deleter &deleter)
        : alloc_(alloc), pointer_(pointer), deleter_(spectator::move(deleter)) { }

    void *deleter(const ::std::type_info &type) noexcept override
    { return type == typeid(Deleter) ? spectator::addressof(deleter_) : nullptr; }

private:
    void destroyObject() noexcept override { deleter_(pointer_); }

    void destroyBlock() noexcept override
    {
        Alloc alloc(alloc_);   // Copy it, because this block is about to go away.
        releaseBlock(this, alloc);
    }

    Alloc alloc_;
    Pointer pointer_;
    Deleter deleter_;
};

// For make_shared. The object is inside of the control block, so that we only
// have to get memory once.
template<typename T, typename Alloc>
class ControlBlockWithObject : public ControlBlock {
public:
    template<typename... Args>
    ControlBlockWithObject(const Alloc &alloc, Args &&... args) : alloc_(alloc)
    {
        allocator_traits<Alloc>::construct(alloc_, object(), spectator::forward<Args>(args)...);
    }

    ~ControlBlockWithObject() { }

    typename remove_cv<T>::type *object() noexcept { return spectator::addressof(object_); }

private:
    void destroyObject() noexcept override
    { allocator_traits<Alloc>::destroy(alloc_, object()); }

    void destroyBlock() noexcept override
    {
        Alloc alloc(alloc_);   // Copy it, because this block is about to go away.
        releaseBlock(this, alloc);
    }

    Alloc alloc_;

    // Being in a union means that it is not created and destroyed along with
    // the block. We have to do that ourselves, so we can choose when.
    union { typename remove_cv<T>::type object_; };
};

// ---- shared_ptr ----

template<typename T>
class weak_ptr;

template<typename T>
class enable_shared_from_this;

template<typename T>
class shared_ptr {
public:
    typedef T element_type;

    constexpr shared_ptr() noexcept : pointer_(nullptr), block_(nullptr) { }
    constexpr shared_ptr(nullptr_t) noexcept : shared_ptr() { }

    // Becomes the first owner of an object. Never do this twice for the same
    // object! The two would not know about each other, and both delete it.
    template<typename U, typename = typename enable_if<is_convertible<U *, T *>::value>::type>
    explicit shared_ptr(U *pointer) : shared_ptr(pointer, default_delete<U>()) { }

    // The same, but with your own way to delete it.
    template<typename U, typename Deleter,
             typename = typename enable_if<is_convertible<U *, T *>::value>::type>
    shared_ptr(U *pointer, Deleter deleter)
        : shared_ptr(pointer, spectator::move(deleter), allocator<char>()) { }

    template<typename Deleter>
    shared_ptr(nullptr_t pointer, Deleter deleter)
        : shared_ptr(pointer, spectator::move(deleter), allocator<char>()) { }

    template<typename U, typename Deleter, typename Alloc,
             typename = typename enable_if<is_convertible<U *, T *>::value>::type>
    shared_ptr(U *pointer, Deleter deleter, Alloc alloc) : pointer_(pointer), block_(nullptr)
    {
        startOwning(pointer, deleter, alloc);
        setWeakThis(pointer);
    }

    template<typename Deleter, typename Alloc>
    shared_ptr(nullptr_t pointer, Deleter deleter, Alloc alloc)
        : pointer_(nullptr), block_(nullptr)
    { startOwning(pointer, deleter, alloc); }

    // Shares the ownership of "owner", but points to something else. This is
    // for pointing at a part of an object, while keeping all of it alive.
    template<typename U>
    shared_ptr(const shared_ptr<U> &owner, T *pointer) noexcept
        : pointer_(pointer), block_(owner.block_)
    { if (block_ != nullptr) block_->addOwner(); }

    shared_ptr(const shared_ptr &other) noexcept : shared_ptr(other, other.pointer_) { }

    template<typename U, typename = typename enable_if<is_convertible<U *, T *>::value>::type>
    shared_ptr(const shared_ptr<U> &other) noexcept : shared_ptr(other, other.pointer_) { }

    // When moving, the number of owners stays the same.
    shared_ptr(shared_ptr &&other) noexcept : shared_ptr() { swap(other); }

    template<typename U, typename = typename enable_if<is_convertible<U *, T *>::value>::type>
    shared_ptr(shared_ptr<U> &&other) noexcept : pointer_(other.pointer_), block_(other.block_)
    {
        other.pointer_ = nullptr;
        other.block_ = nullptr;
    }

    template<typename U, typename = typename enable_if<is_convertible<U *, T *>::value>::type>
    explicit shared_ptr(const weak_ptr<U> &other) : pointer_(other.pointer_), block_(other.block_)
    {
        if (other.expired()) {
            block_ = nullptr;   // We do not own it, so do not try to clean it up.
            throw bad_weak_ptr();
        }
        block_->addOwner();
    }

    template<typename U, typename Deleter, typename = typename enable_if<
        is_convertible<typename unique_ptr<U, Deleter>::pointer, T *>::value>::type>
    shared_ptr(unique_ptr<U, Deleter> &&other) : pointer_(other.get()), block_(nullptr)
    {
        if (other == nullptr) return;

        // If the unique_ptr only has a reference to its deleter, then we also
        // keep only a reference. (See reference_wrapper in <functional>.)
        typedef typename conditional<
            is_reference<Deleter>::value,
            reference_wrapper<typename remove_reference<Deleter>::type>,
            Deleter
        >::type StoredDeleter;
        typedef ControlBlockWithPointer<
            typename unique_ptr<U, Deleter>::pointer, StoredDeleter, allocator<char>> Block;

        typename unique_ptr<U, Deleter>::pointer pointer = other.get();
        StoredDeleter deleter(spectator::forward<Deleter>(other.get_deleter()));
        block_ = createBlock<Block>(allocator<char>(), pointer, deleter);
        other.release();
        setWeakThis(pointer);
    }

    ~shared_ptr() { if (block_ != nullptr) block_->removeOwner(); }

    // ---- Assigning: make a new one, trade places, and let the old one go ----

    shared_ptr &operator=(const shared_ptr &other) noexcept
    {
        shared_ptr(other).swap(*this);
        return *this;
    }

    template<typename U>
    shared_ptr &operator=(const shared_ptr<U> &other) noexcept
    {
        shared_ptr(other).swap(*this);
        return *this;
    }

    shared_ptr &operator=(shared_ptr &&other) noexcept
    {
        shared_ptr(spectator::move(other)).swap(*this);
        return *this;
    }

    template<typename U>
    shared_ptr &operator=(shared_ptr<U> &&other) noexcept
    {
        shared_ptr(spectator::move(other)).swap(*this);
        return *this;
    }

    template<typename U, typename Deleter>
    shared_ptr &operator=(unique_ptr<U, Deleter> &&other)
    {
        shared_ptr(spectator::move(other)).swap(*this);
        return *this;
    }

    void reset() noexcept { shared_ptr().swap(*this); }

    template<typename U>
    void reset(U *pointer) { shared_ptr(pointer).swap(*this); }

    template<typename U, typename Deleter>
    void reset(U *pointer, Deleter deleter)
    { shared_ptr(pointer, spectator::move(deleter)).swap(*this); }

    template<typename U, typename Deleter, typename Alloc>
    void reset(U *pointer, Deleter deleter, Alloc alloc)
    { shared_ptr(pointer, spectator::move(deleter), alloc).swap(*this); }

    void swap(shared_ptr &other) noexcept
    {
        spectator::swap(pointer_, other.pointer_);
        spectator::swap(block_, other.block_);
    }

    // ---- Using it like a pointer ----

    typename add_lvalue_reference<T>::type operator*() const noexcept { return *pointer_; }
    T *operator->() const noexcept { return pointer_; }
    T *get() const noexcept { return pointer_; }
    explicit operator bool() const noexcept { return pointer_ != nullptr; }

    // ---- Asking about the owners ----

    long use_count() const noexcept { return block_ == nullptr ? 0 : block_->owners(); }
    bool unique() const noexcept { return use_count() == 1; }

    // Gives an order to shared_ptrs based on what they own, instead of what
    // they point to. Those two can differ.
    template<typename U>
    bool owner_before(const shared_ptr<U> &other) const noexcept { return block_ < other.block_; }

    template<typename U>
    bool owner_before(const weak_ptr<U> &other) const noexcept { return block_ < other.block_; }

private:
    template<typename U> friend class shared_ptr;
    template<typename U> friend class weak_ptr;

    template<typename U, typename Alloc, typename... Args>
    friend shared_ptr<U> allocate_shared(const Alloc &alloc, Args &&... args);

    template<typename Deleter, typename U>
    friend Deleter *get_deleter(const shared_ptr<U> &p) noexcept;

    template<typename Pointer, typename Deleter, typename Alloc>
    void startOwning(Pointer pointer, Deleter &deleter, const Alloc &alloc)
    {
        try {
            typedef ControlBlockWithPointer<Pointer, Deleter, Alloc> Block;
            block_ = createBlock<Block>(alloc, pointer, deleter);
        } catch (...) {
            // We promised to take care of the object, so do not leak it.
            deleter(pointer);
            throw;
        }
    }

    // If the object inherits from enable_shared_from_this, then tell it who its
    // owner is. For all other types, the second one is used and does nothing.
    template<typename U>
    void setWeakThis(const enable_shared_from_this<U> *object) noexcept
    {
        if (object != nullptr)
            object->weakThis_ = shared_ptr<U>(
                *this, const_cast<U *>(static_cast<const U *>(object)));
    }

    void setWeakThis(...) noexcept { }

    T *pointer_;
    ControlBlock *block_;
};

// ---- weak_ptr ----

template<typename T>
class weak_ptr {
public:
    typedef T element_type;

    constexpr weak_ptr() noexcept : pointer_(nullptr), block_(nullptr) { }

    weak_ptr(const weak_ptr &other) noexcept : pointer_(other.pointer_), block_(other.block_)
    { if (block_ != nullptr) block_->addObserver(); }

    template<typename U, typename = typename enable_if<is_convertible<U *, T *>::value>::type>
    weak_ptr(const shared_ptr<U> &other) noexcept : pointer_(other.pointer_), block_(other.block_)
    { if (block_ != nullptr) block_->addObserver(); }

    // Going through lock() here makes sure that the object still exists while
    // we convert the pointer. In some cases, that has to look at the object.
    template<typename U, typename = typename enable_if<is_convertible<U *, T *>::value>::type>
    weak_ptr(const weak_ptr<U> &other) noexcept
        : pointer_(other.lock().get()), block_(other.block_)
    { if (block_ != nullptr) block_->addObserver(); }

    ~weak_ptr() { if (block_ != nullptr) block_->removeObserver(); }

    weak_ptr &operator=(const weak_ptr &other) noexcept
    {
        weak_ptr(other).swap(*this);
        return *this;
    }

    template<typename U>
    weak_ptr &operator=(const weak_ptr<U> &other) noexcept
    {
        weak_ptr(other).swap(*this);
        return *this;
    }

    template<typename U>
    weak_ptr &operator=(const shared_ptr<U> &other) noexcept
    {
        weak_ptr(other).swap(*this);
        return *this;
    }

    void reset() noexcept { weak_ptr().swap(*this); }

    void swap(weak_ptr &other) noexcept
    {
        spectator::swap(pointer_, other.pointer_);
        spectator::swap(block_, other.block_);
    }

    long use_count() const noexcept { return block_ == nullptr ? 0 : block_->owners(); }

    // Is the object gone?
    bool expired() const noexcept { return use_count() == 0; }

    // To use the object, you first have to become an owner. If it is gone
    // already, you get an empty shared_ptr.
    shared_ptr<T> lock() const noexcept
    { return expired() ? shared_ptr<T>() : shared_ptr<T>(*this); }

    template<typename U>
    bool owner_before(const shared_ptr<U> &other) const noexcept { return block_ < other.block_; }

    template<typename U>
    bool owner_before(const weak_ptr<U> &other) const noexcept { return block_ < other.block_; }

private:
    template<typename U> friend class shared_ptr;
    template<typename U> friend class weak_ptr;

    T *pointer_;
    ControlBlock *block_;
};

// ---- enable_shared_from_this ----

// Sometimes an object needs a shared_ptr to itself. It cannot write
// shared_ptr<Thing>(this), because that would start counting all over again.
//
// Instead, inherit from this: class Thing : public enable_shared_from_this<Thing>
// The first shared_ptr to the object will leave a weak_ptr in here. Then
// shared_from_this() can use that to make more.
template<typename T>
class enable_shared_from_this {
public:
    shared_ptr<T> shared_from_this() { return shared_ptr<T>(weakThis_); }
    shared_ptr<const T> shared_from_this() const { return shared_ptr<const T>(weakThis_); }

protected:
    constexpr enable_shared_from_this() noexcept : weakThis_() { }
    ~enable_shared_from_this() { }

    // A copy of the object is another object, with owners of its own.
    enable_shared_from_this(const enable_shared_from_this &) noexcept : weakThis_() { }
    enable_shared_from_this &operator=(const enable_shared_from_this &) noexcept { return *this; }

private:
    template<typename U> friend class shared_ptr;

    mutable weak_ptr<T> weakThis_;
};

// ---- Creating an object that is shared from the start ----

template<typename T, typename Alloc, typename... Args>
shared_ptr<T> allocate_shared(const Alloc &alloc, Args &&... args)
{
    typedef typename allocator_traits<Alloc>
        ::template rebind_alloc<typename remove_cv<T>::type> ObjectAlloc;
    typedef ControlBlockWithObject<T, ObjectAlloc> Block;

    Block *block = createBlock<Block>(ObjectAlloc(alloc), spectator::forward<Args>(args)...);
    shared_ptr<T> result;
    result.block_ = block;
    result.pointer_ = block->object();
    result.setWeakThis(block->object());
    return result;
}

template<typename T, typename... Args>
shared_ptr<T> make_shared(Args &&... args)
{
    return spectator::allocate_shared<T>(allocator<typename remove_cv<T>::type>(),
                                         spectator::forward<Args>(args)...);
}

// ---- Casting ----

template<typename T, typename U>
shared_ptr<T> static_pointer_cast(const shared_ptr<U> &p) noexcept
{ return shared_ptr<T>(p, static_cast<T *>(p.get())); }

template<typename T, typename U>
shared_ptr<T> const_pointer_cast(const shared_ptr<U> &p) noexcept
{ return shared_ptr<T>(p, const_cast<T *>(p.get())); }

// Empty if the object is not a T.
template<typename T, typename U>
shared_ptr<T> dynamic_pointer_cast(const shared_ptr<U> &p) noexcept
{
    T *pointer = dynamic_cast<T *>(p.get());
    return pointer == nullptr ? shared_ptr<T>() : shared_ptr<T>(p, pointer);
}

// Returns null if the shared_ptr does not have a deleter of this type.
template<typename Deleter, typename T>
Deleter *get_deleter(const shared_ptr<T> &p) noexcept
{
    if (p.block_ == nullptr) return nullptr;
    return static_cast<Deleter *>(p.block_->deleter(typeid(Deleter)));
}

template<typename T>
void swap(shared_ptr<T> &a, shared_ptr<T> &b) noexcept
{ a.swap(b); }

template<typename T>
void swap(weak_ptr<T> &a, weak_ptr<T> &b) noexcept
{ a.swap(b); }

// ---- Comparing: this looks at the pointers, not at the objects ----

template<typename T, typename U>
bool operator==(const shared_ptr<T> &a, const shared_ptr<U> &b) noexcept
{ return a.get() == b.get(); }

template<typename T, typename U>
bool operator!=(const shared_ptr<T> &a, const shared_ptr<U> &b) noexcept
{ return !(a == b); }

template<typename T, typename U>
bool operator<(const shared_ptr<T> &a, const shared_ptr<U> &b) noexcept
{ return a.get() < b.get(); }

template<typename T, typename U>
bool operator>(const shared_ptr<T> &a, const shared_ptr<U> &b) noexcept
{ return b < a; }

template<typename T, typename U>
bool operator<=(const shared_ptr<T> &a, const shared_ptr<U> &b) noexcept
{ return !(b < a); }

template<typename T, typename U>
bool operator>=(const shared_ptr<T> &a, const shared_ptr<U> &b) noexcept
{ return !(a < b); }

template<typename T>
bool operator==(const shared_ptr<T> &a, nullptr_t) noexcept
{ return !a; }

template<typename T>
bool operator==(nullptr_t, const shared_ptr<T> &a) noexcept
{ return !a; }

template<typename T>
bool operator!=(const shared_ptr<T> &a, nullptr_t) noexcept
{ return static_cast<bool>(a); }

template<typename T>
bool operator!=(nullptr_t, const shared_ptr<T> &a) noexcept
{ return static_cast<bool>(a); }

// Compares by owner. You need this to put weak_ptrs in a set or a map, because
// a weak_ptr may stop pointing at anything, but its owner never changes.
template<typename T>
struct owner_less;

template<typename T>
struct owner_less<shared_ptr<T>> {
    typedef shared_ptr<T> first_argument_type;
    typedef shared_ptr<T> second_argument_type;
    typedef bool result_type;

    bool operator()(const shared_ptr<T> &a, const shared_ptr<T> &b) const { return a.owner_before(b); }
    bool operator()(const shared_ptr<T> &a, const weak_ptr<T> &b) const { return a.owner_before(b); }
    bool operator()(const weak_ptr<T> &a, const shared_ptr<T> &b) const { return a.owner_before(b); }
};

template<typename T>
struct owner_less<weak_ptr<T>> {
    typedef weak_ptr<T> first_argument_type;
    typedef weak_ptr<T> second_argument_type;
    typedef bool result_type;

    bool operator()(const weak_ptr<T> &a, const weak_ptr<T> &b) const { return a.owner_before(b); }
    bool operator()(const shared_ptr<T> &a, const weak_ptr<T> &b) const { return a.owner_before(b); }
    bool operator()(const weak_ptr<T> &a, const shared_ptr<T> &b) const { return a.owner_before(b); }
};

template<typename T>
struct hash<shared_ptr<T>> {
    typedef shared_ptr<T> argument_type;
    typedef size_t result_type;

    size_t operator()(const shared_ptr<T> &p) const noexcept { return hash<T *>()(p.get()); }
};

} // close namespace spectator

#endif
