#ifndef SPECTATOR_UNIQUE_PTR
#define SPECTATOR_UNIQUE_PTR

#include "../basic_types.h"
#include "../functional/hash.h"
#include "../type_traits/logic.h"
#include "../type_traits/other_transformations.h"
#include "../type_traits/supported_operations.h"
#include "../type_traits/type_relationships.h"
#include "../utility/move_forward.h"
#include "../utility/swap.h"

namespace spectator {

// ---- default_delete: how a unique_ptr normally cleans up ----

template<typename T>
struct default_delete {
    constexpr default_delete() noexcept = default;

    // You can use one for a derived class as one for its base class.
    template<typename U, typename = typename enable_if<is_convertible<U *, T *>::value>::type>
    default_delete(const default_delete<U> &) noexcept { }

    void operator()(T *pointer) const
    {
        // If all we have is "class T;", then delete would not know about its
        // destructor, and silently skip it. This turns that into an error.
        static_assert(sizeof(T) > 0, "cannot delete a type that has not been fully defined");
        delete pointer;
    }
};

template<typename T>
struct default_delete<T[]> {
    constexpr default_delete() noexcept = default;

    void operator()(T *pointer) const
    {
        static_assert(sizeof(T) > 0, "cannot delete a type that has not been fully defined");
        delete[] pointer;
    }

    // Deleting an array through a pointer to another type does not work.
    template<typename U>
    void operator()(U *) const = delete;
};

// The pointer type is normally T *, but the deleter can choose another one.
template<typename T, typename Deleter, typename = void>
struct UniquePtrPointer {
    typedef T *type;
};

template<typename T, typename Deleter>
struct UniquePtrPointer<T, Deleter, typename VoidType<
    typename remove_reference<Deleter>::type::pointer>::type> {
    typedef typename remove_reference<Deleter>::type::pointer type;
};

// ---- unique_ptr: a pointer that owns what it points to ----
//
// When the unique_ptr goes away, it deletes the object, so you cannot forget
// to. There is always exactly one owner. That is why you cannot copy a
// unique_ptr, but only move it: the new one then becomes the owner, and the old
// one is empty.
template<typename T, typename Deleter = default_delete<T>>
class unique_ptr {
public:
    typedef typename UniquePtrPointer<T, Deleter>::type pointer;
    typedef T element_type;
    typedef Deleter deleter_type;

    constexpr unique_ptr() noexcept : pointer_(), deleter_()
    { static_assert(!is_pointer<Deleter>::value, "a function pointer as deleter must be given"); }

    constexpr unique_ptr(nullptr_t) noexcept : unique_ptr() { }

    explicit unique_ptr(pointer p) noexcept : pointer_(p), deleter_()
    { static_assert(!is_pointer<Deleter>::value, "a function pointer as deleter must be given"); }

    unique_ptr(pointer p,
               typename conditional<is_reference<Deleter>::value,
                                    Deleter, const Deleter &>::type deleter) noexcept
        : pointer_(p), deleter_(deleter) { }

    unique_ptr(pointer p, typename remove_reference<Deleter>::type &&deleter) noexcept
        : pointer_(p), deleter_(spectator::move(deleter))
    { static_assert(!is_reference<Deleter>::value, "this would refer to a temporary deleter"); }

    unique_ptr(unique_ptr &&other) noexcept
        : pointer_(other.release()),
          deleter_(spectator::forward<Deleter>(other.get_deleter())) { }

    // From a unique_ptr to another type, such as a derived class.
    template<typename U, typename E, typename = typename enable_if<
        is_convertible<typename unique_ptr<U, E>::pointer, pointer>::value &&
        !is_array<U>::value &&
        (is_reference<Deleter>::value ? is_same<E, Deleter>::value
                                      : is_convertible<E, Deleter>::value)>::type>
    unique_ptr(unique_ptr<U, E> &&other) noexcept
        : pointer_(other.release()),
          deleter_(spectator::forward<E>(other.get_deleter())) { }

    unique_ptr(const unique_ptr &) = delete;
    unique_ptr &operator=(const unique_ptr &) = delete;

    ~unique_ptr() { if (get() != nullptr) get_deleter()(get()); }

    unique_ptr &operator=(unique_ptr &&other) noexcept
    {
        reset(other.release());
        get_deleter() = spectator::forward<Deleter>(other.get_deleter());
        return *this;
    }

    template<typename U, typename E, typename = typename enable_if<
        is_convertible<typename unique_ptr<U, E>::pointer, pointer>::value &&
        !is_array<U>::value>::type>
    unique_ptr &operator=(unique_ptr<U, E> &&other) noexcept
    {
        reset(other.release());
        get_deleter() = spectator::forward<E>(other.get_deleter());
        return *this;
    }

    unique_ptr &operator=(nullptr_t) noexcept
    {
        reset();
        return *this;
    }

    // ---- Using it like a pointer ----

    typename add_lvalue_reference<T>::type operator*() const { return *get(); }
    pointer operator->() const noexcept { return get(); }
    pointer get() const noexcept { return pointer_; }

    Deleter &get_deleter() noexcept { return deleter_; }
    const Deleter &get_deleter() const noexcept { return deleter_; }

    // Lets you write: if (pointer) ...
    explicit operator bool() const noexcept { return get() != nullptr; }

    // ---- Changing what it owns ----

    // Gives up ownership, without deleting. From now on, that is your job.
    pointer release() noexcept
    {
        pointer old = pointer_;
        pointer_ = pointer();
        return old;
    }

    // Deletes the object, and takes ownership of another one. The order here
    // matters: while the old object is being deleted, it could use this
    // unique_ptr, and then it must not find itself in there.
    void reset(pointer p = pointer()) noexcept
    {
        pointer old = pointer_;
        pointer_ = p;
        if (old != nullptr) get_deleter()(old);
    }

    void swap(unique_ptr &other) noexcept
    {
        using spectator::swap;
        swap(pointer_, other.pointer_);
        swap(deleter_, other.deleter_);
    }

private:
    // Real standard libraries use a trick to make an empty deleter take up no
    // space at all. We keep it simple.
    pointer pointer_;
    Deleter deleter_;
};

// For arrays. It has [] instead of * and ->, and it uses delete[].
template<typename T, typename Deleter>
class unique_ptr<T[], Deleter> {
public:
    typedef typename UniquePtrPointer<T, Deleter>::type pointer;
    typedef T element_type;
    typedef Deleter deleter_type;

    constexpr unique_ptr() noexcept : pointer_(), deleter_()
    { static_assert(!is_pointer<Deleter>::value, "a function pointer as deleter must be given"); }

    constexpr unique_ptr(nullptr_t) noexcept : unique_ptr() { }

    explicit unique_ptr(pointer p) noexcept : pointer_(p), deleter_()
    { static_assert(!is_pointer<Deleter>::value, "a function pointer as deleter must be given"); }

    unique_ptr(pointer p,
               typename conditional<is_reference<Deleter>::value,
                                    Deleter, const Deleter &>::type deleter) noexcept
        : pointer_(p), deleter_(deleter) { }

    unique_ptr(pointer p, typename remove_reference<Deleter>::type &&deleter) noexcept
        : pointer_(p), deleter_(spectator::move(deleter))
    { static_assert(!is_reference<Deleter>::value, "this would refer to a temporary deleter"); }

    unique_ptr(unique_ptr &&other) noexcept
        : pointer_(other.release()),
          deleter_(spectator::forward<Deleter>(other.get_deleter())) { }

    unique_ptr(const unique_ptr &) = delete;
    unique_ptr &operator=(const unique_ptr &) = delete;

    ~unique_ptr() { if (get() != nullptr) get_deleter()(get()); }

    unique_ptr &operator=(unique_ptr &&other) noexcept
    {
        reset(other.release());
        get_deleter() = spectator::forward<Deleter>(other.get_deleter());
        return *this;
    }

    unique_ptr &operator=(nullptr_t) noexcept
    {
        reset();
        return *this;
    }

    T &operator[](size_t index) const { return get()[index]; }
    pointer get() const noexcept { return pointer_; }

    Deleter &get_deleter() noexcept { return deleter_; }
    const Deleter &get_deleter() const noexcept { return deleter_; }

    explicit operator bool() const noexcept { return get() != nullptr; }

    pointer release() noexcept
    {
        pointer old = pointer_;
        pointer_ = pointer();
        return old;
    }

    void reset(pointer p = pointer()) noexcept
    {
        pointer old = pointer_;
        pointer_ = p;
        if (old != nullptr) get_deleter()(old);
    }

    void reset(nullptr_t) noexcept { reset(pointer()); }

    // As with default_delete, a pointer to another type does not work.
    template<typename U>
    void reset(U) = delete;

    void swap(unique_ptr &other) noexcept
    {
        using spectator::swap;
        swap(pointer_, other.pointer_);
        swap(deleter_, other.deleter_);
    }

private:
    pointer pointer_;
    Deleter deleter_;
};

template<typename T, typename Deleter>
void swap(unique_ptr<T, Deleter> &a, unique_ptr<T, Deleter> &b) noexcept
{ a.swap(b); }

// ---- Comparing: this looks at the pointers, not at the objects ----

template<typename T, typename D, typename U, typename E>
bool operator==(const unique_ptr<T, D> &a, const unique_ptr<U, E> &b)
{ return a.get() == b.get(); }

template<typename T, typename D, typename U, typename E>
bool operator!=(const unique_ptr<T, D> &a, const unique_ptr<U, E> &b)
{ return !(a == b); }

template<typename T, typename D, typename U, typename E>
bool operator<(const unique_ptr<T, D> &a, const unique_ptr<U, E> &b)
{ return a.get() < b.get(); }

template<typename T, typename D, typename U, typename E>
bool operator>(const unique_ptr<T, D> &a, const unique_ptr<U, E> &b)
{ return b < a; }

template<typename T, typename D, typename U, typename E>
bool operator<=(const unique_ptr<T, D> &a, const unique_ptr<U, E> &b)
{ return !(b < a); }

template<typename T, typename D, typename U, typename E>
bool operator>=(const unique_ptr<T, D> &a, const unique_ptr<U, E> &b)
{ return !(a < b); }

template<typename T, typename D>
bool operator==(const unique_ptr<T, D> &a, nullptr_t) noexcept
{ return !a; }

template<typename T, typename D>
bool operator==(nullptr_t, const unique_ptr<T, D> &a) noexcept
{ return !a; }

template<typename T, typename D>
bool operator!=(const unique_ptr<T, D> &a, nullptr_t) noexcept
{ return static_cast<bool>(a); }

template<typename T, typename D>
bool operator!=(nullptr_t, const unique_ptr<T, D> &a) noexcept
{ return static_cast<bool>(a); }

template<typename T, typename D>
struct hash<unique_ptr<T, D>> {
    typedef unique_ptr<T, D> argument_type;
    typedef size_t result_type;

    size_t operator()(const unique_ptr<T, D> &p) const
    { return hash<typename unique_ptr<T, D>::pointer>()(p.get()); }
};

} // close namespace spectator

#endif
