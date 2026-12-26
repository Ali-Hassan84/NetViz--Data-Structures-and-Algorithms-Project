#pragma once
#include "dynamic_array.h"

struct HeapItem {
    double key;
    int value;
};

// the smallest key lives at the root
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

// move the last item to the root and follow the smaller child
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

        if (leftChild < heap.items.size && items[leftChild].key < items[smallestChild].key) {
            smallestChild = leftChild;
        }

        if (rightChild < heap.items.size && items[rightChild].key < items[smallestChild].key) {
            smallestChild = rightChild;
        }

        if (smallestChild == index) break;

        SwapHeapItems(items[index], items[smallestChild]);
        index = smallestChild;
    }

    return smallest;
}
