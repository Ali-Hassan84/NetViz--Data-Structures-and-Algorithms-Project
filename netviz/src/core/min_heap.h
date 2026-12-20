// min_heap.h - binary min-heap (priority queue) used by Dijkstra.
//
// The smallest key is always at items.data[0]. Think of the array as a binary
// tree: index i has children 2*i + 1 and 2*i + 2, and parent (i - 1) / 2.
//
// Dijkstra uses "lazy deletion": when a shorter distance is found, a new item
// is added to the heap and the older, larger item is ignored when it pops out.
#pragma once
#include "dyn_array.h"

struct HeapItem {
    double key;      // distance / priority; smaller comes out first
    int value;       // node index
};

struct MinHeap {
    DynArray<HeapItem> items;
};

inline bool MinHeapEmpty(const MinHeap& heap) {
    return heap.items.size == 0;
}

inline void MinHeapFree(MinHeap& heap) {
    DynArrayFree(heap.items);
}

inline void SwapHeapItems(HeapItem& a, HeapItem& b) {
    HeapItem temporary = a;
    a = b;
    b = temporary;
}

// Add a new item at the end, then move it up until its parent is no larger.
inline void MinHeapPush(MinHeap& heap, double key, int value) {
    HeapItem item;
    item.key = key;
    item.value = value;

    DynArrayPush(heap.items, item);

    int index = heap.items.size - 1;
    HeapItem* items = heap.items.data;

    while (index > 0) {
        int parent = (index - 1) / 2;

        if (items[parent].key <= items[index].key) break;

        SwapHeapItems(items[parent], items[index]);
        index = parent;
    }
}

// Remove and return the smallest item.
// The last item is moved to the root, then moved down until both children are
// no smaller than it. Precondition: the heap is not empty.
inline HeapItem MinHeapPop(MinHeap& heap) {
    HeapItem* items = heap.items.data;
    HeapItem smallest = items[0];

    int lastIndex = heap.items.size - 1;
    items[0] = items[lastIndex];
    heap.items.size = lastIndex;

    int index = 0;

    while (true) {
        int leftChild = 2 * index + 1;
        int rightChild = leftChild + 1;
        int smallestChild = index;

        if (leftChild < heap.items.size &&
            items[leftChild].key < items[smallestChild].key) {
            smallestChild = leftChild;
        }

        if (rightChild < heap.items.size &&
            items[rightChild].key < items[smallestChild].key) {
            smallestChild = rightChild;
        }

        if (smallestChild == index) break;

        SwapHeapItems(items[index], items[smallestChild]);
        index = smallestChild;
    }

    return smallest;
}
