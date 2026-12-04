/* First-fit allocator for one contiguous PIC RAM bank. SPDX-License-Identifier: MIT */
#ifndef EASYPIC_MEMORY_MANAGER_H
#define EASYPIC_MEMORY_MANAGER_H
#include "detail/driver_state.h"
#ifndef HEAP_SIZE
#define HEAP_SIZE 32
typedef unsigned char ep_mm_arena_t[HEAP_SIZE];
EP_DECLARE_STATE(ep_mm_arena_t, ep_mm_heap);
static void ep_mm_reserve(void) { EP_RESERVE_STATE(ep_mm_heap,32); }
#define EP_MM_STORAGE() ep_mm_reserve()
#else
#if HEAP_SIZE < 2 || HEAP_SIZE > 96
#error "EasyPIC memory manager: HEAP_SIZE must be 2 to 96 bytes in one PIC RAM bank"
#endif
/* An explicitly sized heap is part of the application's RAM configuration. */
static unsigned char ep_mm_heap[HEAP_SIZE];
#define EP_MM_STORAGE() ((void)0)
#endif

/* Each block has one header: high bit allocated, low bits payload length.
 * Adjacent free blocks are merged on release. The allocator is single-threaded. */
#define EP_MM_USED 0x80u
/* MM_Init has no nested calls. It invalidates all outstanding allocations. */
#define MM_Init() (EP_MM_STORAGE(), (void)(ep_mm_heap[0] = HEAP_SIZE-1u))
/* Malloc internal depth zero. */
static void *ep_mm_alloc(unsigned long size) {
    if (!size || size>=HEAP_SIZE) return 0;
    unsigned char request = (unsigned char)size;
    for (unsigned char i=0;i<HEAP_SIZE;) {
        unsigned char header=ep_mm_heap[i], length=header & 127u;
        if (length >= HEAP_SIZE-i) return 0;
        if (!(header & EP_MM_USED) && length>=request) {
            if (length>request) ep_mm_heap[i+1u+request]=(unsigned char)(length-request-1u);
            ep_mm_heap[i]=EP_MM_USED | request;
            return &ep_mm_heap[i+1u];
        }
        i+=(unsigned char)(length+1u);
    }
    return 0;
}
/* FreeMem internal depth zero. Invalid pointers, sizes and repeat frees do nothing. */
static void ep_mm_free(void *p,unsigned long size) {
    unsigned char previous=255;
    for (unsigned char i=0;i<HEAP_SIZE;) {
        unsigned char header=ep_mm_heap[i], length=header & 127u;
        if (length>=HEAP_SIZE-i) return;
        unsigned char next=(unsigned char)(i+length+1u);
        if ((header & EP_MM_USED) && p==&ep_mm_heap[i+1u] && size==length) {
            if (next<HEAP_SIZE && !(ep_mm_heap[next] & EP_MM_USED))
                length+=(unsigned char)(1u+ep_mm_heap[next]);
            ep_mm_heap[i]=length;
            if (previous!=255 && !(ep_mm_heap[previous] & EP_MM_USED))
                ep_mm_heap[previous]+=(unsigned char)(length+1u);
            return;
        }
        previous=i; i=next;
    }
}
/* Both queries have depth zero; counts exclude block headers. */
static unsigned long ep_mm_available(unsigned char total) {
    unsigned char available=0;
    for (unsigned char i=0;i<HEAP_SIZE;) {
        unsigned char header=ep_mm_heap[i], length=header & 127u;
        if (length>=HEAP_SIZE-i) return 0;
        if (!(header & EP_MM_USED)) {
            if (total) available+=length;
            else if (length>available) available=length;
        }
        i+=(unsigned char)(length+1u);
    }
    return available;
}
#define Malloc(n) (EP_MM_STORAGE(),ep_mm_alloc(n))
#define FreeMem(p,n) (EP_MM_STORAGE(),ep_mm_free((p),(n)))
#define MM_LargestFreeMemBlock() (EP_MM_STORAGE(),ep_mm_available(0))
#define MM_TotalFreeMemSize() (EP_MM_STORAGE(),ep_mm_available(1))
#endif
