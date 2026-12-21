// blur-nx Switch 2: the heap's room left, for the memory rules that read newlib's break (sbrk/fake_heap_end).
// On the Switch 2 libounce's mimalloc manages the heap and newlib's variables read as 0 room, so every rule took the
// heap for full: textures and pooled render-target images released at every check (a recycled resolve destination
// showed old frames: horizontal ghost bands across the scene), upload ring and command buffers trimmed. There the
// room is libounce's heapGetFreeSize() (a lower bound); elsewhere the break as before.
#pragma once
#if defined(__SWITCH2__)
#include <cstdint>
extern "C" {
#include <switch2/memory/heap.h>  // a C header without extern "C"
}
#define RENUT_HEAP_ROOM(top) (static_cast<void>(top), uint64_t(heapGetFreeSize()))
#else
#define RENUT_HEAP_ROOM(top) (((top) && fake_heap_end > (top)) ? uint64_t(fake_heap_end - (top)) : 0)
#endif
