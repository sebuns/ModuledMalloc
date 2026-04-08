#ifndef PORTING_BACKEND_BRIDGE_CONTRACT_H
#define PORTING_BACKEND_BRIDGE_CONTRACT_H

#include <stddef.h>

/* Contract for external allocator bridge symbols.
   Backends may define one or both symbols. If absent, glibc falls back to
   its native allocator path through null weak-symbol resolution. */
extern void *__porting_jemalloc_malloc (size_t bytes);
extern void *__porting_tcmalloc_malloc (size_t bytes);

#endif /* PORTING_BACKEND_BRIDGE_CONTRACT_H */
