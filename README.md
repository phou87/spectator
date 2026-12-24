# spectator

A version of the C++ standard library that is easy to read, for people who are new to C++.

The real standard library is hard to read. It has to be as fast as possible, work with every compiler, and avoid every name that you might use yourself, so it is full of `_Ugly__Names` and macros. This one does the same things (nearly everything in the core of the **C++11** library), but it is written to be read. Every file starts by explaining the idea behind it.

If we can choose between simple code and slightly faster code, we take the simple code. Only the big differences stay: finding something in a `set` still takes a few steps, even if it has a million elements.

Use it to find out how things work. For real programs, use the real one.

## Trying it

You need a compiler that knows C++11, such as g++ or clang. There is nothing to build, because everything is in headers.

```cpp
// hello.cpp
#include <spectator/map>
#include <spectator/string>
#include <cstdio>

int main()
{
    spectator::map<spectator::string, int> ages = {{"Bob", 41}, {"Ada", 36}};
    ages["Eve"] = 29;
    for (const auto &person : ages)
        std::printf("%s is %d\n", person.first.c_str(), person.second);
}
```

```
g++ -std=c++11 -I std/include hello.cpp -o hello
./hello
```

Everything has the name that it has in the real library, but in `spectator::` instead of `std::`.

## Where to start reading

Each header that you can include is a file in [std/include/spectator](std/include/spectator). The bigger ones are divided into smaller files in `parts/`. This order goes from easy to hard:

1. [`parts/utility/pair.h`](std/include/spectator/parts/utility/pair.h) and [`array`](std/include/spectator/array): small and simple classes.
2. [`parts/algorithm/searching.h`](std/include/spectator/parts/algorithm/searching.h): how one function can work for every container.
3. [`parts/utility/move_forward.h`](std/include/spectator/parts/utility/move_forward.h): what `move` really does.
4. [`vector`](std/include/spectator/vector): an array that grows. If you only read one file, read this one.
5. [`list`](std/include/spectator/list) and [`deque`](std/include/spectator/deque): two other ways to store a sequence.
6. [`parts/memory/unique_ptr.h`](std/include/spectator/parts/memory/unique_ptr.h) and [`shared_ptr.h`](std/include/spectator/parts/memory/shared_ptr.h): pointers that clean up after themselves.
7. [`parts/containers/sorted_tree.h`](std/include/spectator/parts/containers/sorted_tree.h): how `set` and `map` find things quickly.
8. [`parts/containers/hash_table.h`](std/include/spectator/parts/containers/hash_table.h): how `unordered_set` and `unordered_map` find things even quicker.
9. [`parts/algorithm/sorting.h`](std/include/spectator/parts/algorithm/sorting.h): how `sort` works.
10. [`parts/type_traits`](std/include/spectator/parts/type_traits), [`parts/functional/function.h`](std/include/spectator/parts/functional/function.h) and [`tuple`](std/include/spectator/tuple): code that asks questions about types. This is the hardest part.

## How the code is written

- `snake_case` names, such as `push_back`, are part of the standard. `CamelCase` and `camelCase` names, such as `SortedTree`, are our own helpers. You won't find those in the real library.
- Members that end in `_`, such as `size_`, are private.
- There are no macros, except for the include guards.
- `spectator::move` and `spectator::forward` are always written in full. Otherwise the compiler could pick a function with the same name from somewhere else. `swap(a, b)` is written without it on purpose, so that a type can bring its own `swap`.
- Only C++11 is used. Nothing from a later version.

Some things can't be written in C++ itself, or have to be the exact types that the compiler knows. Only for those do we use the real library or the compiler: `initializer_list`, `type_info`, `exception`, `bad_alloc`, placement `new`, a few C functions such as `snprintf`, and questions about types that only the compiler can answer, such as `__is_enum`.

## What is different from the real library

Not included:

- Everything outside of the core: streams, `locale`, `regex`, threads, `atomic`, `chrono`, `ratio`, `random`, `complex` and `valarray`. To print a `spectator::string`, use `c_str()`.
- What C++11 already called deprecated, such as `auto_ptr` and `bind1st`.
- Some rarely used corners: `scoped_allocator_adaptor` and the constructors that pass an allocator on to the elements, `get_temporary_buffer`, `pointer_safety`, and the parts of `char_traits` that are for streams.

Works differently:

- `shared_ptr` counts its owners with an ordinary number. So don't share one between threads.
- `set` and `map` use an AVL tree, where most real libraries use a red-black tree. It does the same, and is easier to explain.
- An empty deleter, comparison or allocator takes up a little space in the object. Real libraries use tricks to avoid that.
- `vector<bool>` is an ordinary vector, and `bitset` is an array of `bool`. Real libraries pack 8 of them in a byte. So `vector<bool>` has no `flip()`, and you can't `hash` it.
- `string` always gets memory from its allocator. Real libraries keep short text inside the object.
- `sort` is a heap sort, where most real libraries use a mix of three methods.
- `stable_sort` always needs extra memory.
- `set`, `map` and the `unordered_` ones ignore the hint that you can give to `insert`. Only `multiset` and `multimap` use it.
- Containers only work with allocators that use ordinary pointers.
- Our algorithms work with our iterators and with pointers, but not with all iterators of the real library.

## Running the tests

```
cd std/tests
make
```

Most of the tests do the same random things with our library and with the real one, and check that the results are the same. To use another compiler, or to look for memory errors as well:

```
make clean && make CXX=clang++
make clean && make EXTRA="-fsanitize=address,undefined"
```
