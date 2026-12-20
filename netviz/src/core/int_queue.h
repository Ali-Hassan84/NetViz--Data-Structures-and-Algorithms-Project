// int_queue.h - fixed-capacity FIFO queue of integers, stored in an array.
//
// BFS adds each node at most once, so a queue with room for every node can
// never overflow. We do not need wrap-around: head only moves forward, and
// tail is also the total number of items pushed so far.
#pragma once
#include <cstdlib>

struct IntQueue {
    int* data = nullptr;
    int head = 0;       // index of the next item to pop
    int tail = 0;       // index where the next pushed item will go
};

inline void IntQueueInit(IntQueue& queue, int capacity) {
    int safeCapacity = (capacity > 0) ? capacity : 1;
    queue.data = static_cast<int*>(std::malloc(sizeof(int) * safeCapacity));
    queue.head = 0;
    queue.tail = 0;
}

inline void IntQueueFree(IntQueue& queue) {
    std::free(queue.data);
    queue.data = nullptr;
}

inline bool IntQueueEmpty(const IntQueue& queue) {
    return queue.head == queue.tail;
}

inline void IntQueuePush(IntQueue& queue, int value) {
    queue.data[queue.tail] = value;
    queue.tail++;
}

inline int IntQueuePop(IntQueue& queue) {
    int value = queue.data[queue.head];
    queue.head++;
    return value;
}
