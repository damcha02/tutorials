# Spot the Bug: 10 C++ interview questions

Ten short programs that compile, look reasonable, and are wrong. Each folder has the buggy
version (`bug.cpp`) and the fixed one (`fix.cpp`). Try to find the bug before you open the fix.

| # | Bug | Topic | Files |
|---|---|---|---|
| 1 | Early `throw` skips `delete[]` | Memory leaks, RAII | [bug](01-memory-leak/bug.cpp) · [fix](01-memory-leak/fix.cpp) |
| 2 | Two objects own each other through `shared_ptr` | Smart pointers, `weak_ptr` | [bug](02-shared-ptr-cycle/bug.cpp) · [fix](02-shared-ptr-cycle/fix.cpp) |
| 3 | Compiler-generated copy shares a raw pointer | Rule of three / five / zero | [bug](03-rule-of-three/bug.cpp) · [fix](03-rule-of-three/fix.cpp) |
| 4 | `std::move` on a `const` object silently copies | Move semantics | [bug](04-move-from-const/bug.cpp) · [fix](04-move-from-const/fix.cpp) |
| 5 | Deleting through a base pointer without a virtual destructor | Virtual destructors | [bug](05-virtual-destructor/bug.cpp) · [fix](05-virtual-destructor/fix.cpp) |
| 6 | `std::vector<Animal>` slices off the derived part | Object slicing | [bug](06-object-slicing/bug.cpp) · [fix](06-object-slicing/fix.cpp) |
| 7 | `map[key]` inserts missing keys | `std::map` | [bug](07-map-subscript/bug.cpp) · [fix](07-map-subscript/fix.cpp) |
| 8 | `push_back` while iterating the same vector | Iterator invalidation | [bug](08-iterator-invalidation/bug.cpp) · [fix](08-iterator-invalidation/fix.cpp) |
| 9 | `i <= 5` reads past the end of an array | Undefined behavior | [bug](09-out-of-bounds/bug.cpp) · [fix](09-out-of-bounds/fix.cpp) |
| 10 | Two threads `++` a plain `int` | Data races, `std::atomic` | [bug](10-data-race/bug.cpp) · [fix](10-data-race/fix.cpp) |

## Build and run

Turn on AddressSanitizer to see the memory bugs (1, 3, 8, 9) reported:

```bash
g++ -std=c++17 -g -fsanitize=address 01-memory-leak/bug.cpp -o bug && ./bug
```

Bug 10 needs threads:

```bash
g++ -std=c++17 -g -pthread 10-data-race/bug.cpp -o bug && ./bug
```
