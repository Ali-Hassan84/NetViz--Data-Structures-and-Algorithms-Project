#pragma once
#include <cstdio>
#include <cstdlib>
#include <type_traits>

template <typename T> struct DynArray {
    T* data = nullptr;
    int size = 0;
    int capacity = 0;
};

template <typename T> void DynArrayReserve(DynArray<T>& array, int minCapacity) {
    // realloc moves bytes without calling constructors
    static_assert(std::is_trivially_copyable<T>::value, "DynArray needs trivially copyable T");

    if (minCapacity <= array.capacity) return;

    int newCapacity = (array.capacity > 0) ? array.capacity : 4;
    while (newCapacity < minCapacity) {
        newCapacity = newCapacity * 2;
    }

    T* newData = static_cast<T*>(std::realloc(array.data, sizeof(T) * static_cast<size_t>(newCapacity)));

    if (newData == nullptr) {
        std::fprintf(stderr, "fatal: out of memory\n");
        std::abort();
    }

    array.data = newData;
    array.capacity = newCapacity;
}

template <typename T> void DynArrayPush(DynArray<T>& array, const T& value) {
    DynArrayReserve(array, array.size + 1);
    array.data[array.size] = value;
    array.size++;
}

// this saves a shift when order does not matter
template <typename T> void DynArraySwapRemove(DynArray<T>& array, int i) {
    array.data[i] = array.data[array.size - 1];
    array.size--;
}

template <typename T> void DynArrayClear(DynArray<T>& array) {
    array.size = 0;
}

template <typename T> void DynArrayFree(DynArray<T>& array) {
    std::free(array.data);
    array.data = nullptr;
    array.size = 0;
    array.capacity = 0;
}
