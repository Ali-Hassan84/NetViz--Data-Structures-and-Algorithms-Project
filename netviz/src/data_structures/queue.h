#pragma once
#include <cstdlib>

// each node enters once, so bfs needs no wraparound
struct IntQueue {
    int* data = nullptr;
    int head = 0;
    int tail = 0;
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
