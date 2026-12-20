// dyn_array.h - a small growable array (our own replacement for std::vector).
//
// data[0 .. size-1] hold the current elements. "capacity" is how many elements
// fit before the memory must grow. Doubling the capacity keeps push O(1) on
// average. Reallocation uses realloc, so T must be a plain copyable type
// (ints, pointers, small structs) and must not contain std::string.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <type_traits>

template <typename T>
struct DynArray {
    T*  data     = nullptr;
    int size     = 0;
    int capacity = 0;
};

// Make sure the array can hold at least minCapacity elements.
template <typename T>
void DynArrayReserve(DynArray<T>& array, int minCapacity) {
    static_assert(std::is_trivially_copyable<T>::value,
                  "DynArray needs trivially copyable T");

    if (minCapacity <= array.capacity) return;

    int newCapacity = (array.capacity > 0) ? array.capacity : 4;
    while (newCapacity < minCapacity) {
        newCapacity = newCapacity * 2;
    }

    T* newData = static_cast<T*>(
        std::realloc(array.data, sizeof(T) * static_cast<size_t>(newCapacity)));

    if (newData == nullptr) {
        std::fprintf(stderr, "fatal: out of memory\n");
        std::abort();
    }

    array.data = newData;
    array.capacity = newCapacity;
}

// Add one element at the end.
template <typename T>
void DynArrayPush(DynArray<T>& array, const T& value) {
    DynArrayReserve(array, array.size + 1);
    array.data[array.size] = value;
    array.size++;
}

// Remove element at index i in O(1) by copying the last element into its
// place. This does not keep the original order.
template <typename T>
void DynArraySwapRemove(DynArray<T>& array, int i) {
    array.data[i] = array.data[array.size - 1];
    array.size--;
}

// Make the array empty without freeing its memory.
template <typename T>
void DynArrayClear(DynArray<T>& array) {
    array.size = 0;
}

// Free the memory and reset the array to its initial empty state.
template <typename T>
void DynArrayFree(DynArray<T>& array) {
    std::free(array.data);
    array.data = nullptr;
    array.size = 0;
    array.capacity = 0;
}
