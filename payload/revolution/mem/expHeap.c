#include "expHeap.h"

#include <revolution.h>

void *REPLACED(MEMAllocFromExpHeapEx)(MEMHeapHandle heap, u32 size, int align);
u32 MEMAllocFromExpHeapExNoPanic = 0;

void MEMExGetExpHeapStats(MEMHeapHandle heap, u32 *totalSize, u32 *freeSize, u32 *largestFree) {
    *totalSize = 0;
    *freeSize = 0;
    *largestFree = 0;
    if (!heap || heap->signature != MEMi_EXPHEAP_SIGNATURE) {
        return;
    }
    // MEMiHeapHead::heapStart and heapEnd.
    *totalSize = *(u32 *)((u8 *)heap + 0x1c) - *(u32 *)((u8 *)heap + 0x18);
    MEMiExpHeapHead *heapHead = (MEMiExpHeapHead *)(heap + 1);
    for (MEMiExpHeapMBlockHead *blockHead = heapHead->mbFreeList.head; blockHead;
            blockHead = blockHead->mbHeadNext) {
        *freeSize += blockHead->blockSize;
        if (blockHead->blockSize > *largestFree) {
            *largestFree = blockHead->blockSize;
        }
    }
}

REPLACE void *MEMAllocFromExpHeapEx(MEMHeapHandle heap, u32 size, int align) {
    void *memBlock = REPLACED(MEMAllocFromExpHeapEx)(heap, size, align);
    if (!memBlock && !MEMAllocFromExpHeapExNoPanic) {
        u32 totalSize, freeSize, largestFree;
        MEMExGetExpHeapStats(heap, &totalSize, &freeSize, &largestFree);
        const char *heapName = SP_DescribeHeap(heap);
        SP_LOG("Out of memory: wanted 0x%x (align %d) from heap %p, %s (size 0x%x, free 0x%x, "
               "largest 0x%x)",
                size, align, heap, heapName, totalSize, freeSize, largestFree);
        panic("Out of memory!\n"
              "Wanted 0x%x (align %d) from heap %p (%s)\n"
              "Size 0x%x, free 0x%x, largest free block 0x%x",
                size, align, heap, heapName, totalSize, freeSize, largestFree);
    }
    return memBlock;
}

BOOL MEMExIsAllocatedFromExpHeap(MEMHeapHandle heap, const void *memBlock) {
    MEMiExpHeapHead *heapHead = (MEMiExpHeapHead *)(heap + 1);
    for (MEMiExpHeapMBlockHead *blockHead = heapHead->mbFreeList.head; blockHead;
            blockHead = blockHead->mbHeadNext) {
        if ((void *)blockHead <= memBlock &&
                memBlock < (void *)((u8 *)blockHead + sizeof(MEMiExpHeapMBlockHead) +
                                   blockHead->blockSize)) {
            return false;
        }
    }
    return true;
}
