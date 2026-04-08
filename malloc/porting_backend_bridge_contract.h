#ifndef PORTING_BACKEND_BRIDGE_CONTRACT_H
#define PORTING_BACKEND_BRIDGE_CONTRACT_H

#include <stddef.h>

/* Contract for external allocator bridge symbols.
   Backends may define one or both symbols. If absent, glibc falls back to
   its native allocator path through null weak-symbol resolution. */
extern void *__porting_jemalloc_malloc (size_t bytes);
extern void *__porting_tcmalloc_malloc (size_t bytes);
extern void *__porting_jemalloc_realloc (void *oldmem, size_t bytes);
extern void *__porting_tcmalloc_realloc (void *oldmem, size_t bytes);
extern void *__porting_jemalloc_calloc (size_t n, size_t elem_size);
extern void *__porting_tcmalloc_calloc (size_t n, size_t elem_size);
extern void *__porting_jemalloc_memalign (size_t alignment, size_t bytes);
extern void *__porting_tcmalloc_memalign (size_t alignment, size_t bytes);
extern int __porting_jemalloc_free (void *mem);
extern int __porting_tcmalloc_free (void *mem);
extern unsigned long __porting_bridge_hits (int lane);
extern void __porting_bridge_hits_reset (void);
extern void __porting_bridge_selftest_maybe_run (void);

#endif /* PORTING_BACKEND_BRIDGE_CONTRACT_H */
