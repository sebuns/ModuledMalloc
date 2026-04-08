/* Pre-port bridge symbol providers.
   These placeholders intentionally return NULL until real allocator backend
   wiring lands. */

#include <stddef.h>

/* Optional backend entrypoints.
   Real backend wiring can provide any subset of these symbols. */
extern void *__porting_backend_jemalloc_malloc (size_t) __attribute__ ((weak));
extern void *__porting_backend_tcmalloc_malloc (size_t) __attribute__ ((weak));
extern void *__porting_backend_jemalloc_realloc (void *, size_t)
  __attribute__ ((weak));
extern void *__porting_backend_tcmalloc_realloc (void *, size_t)
  __attribute__ ((weak));
extern void *__porting_backend_jemalloc_calloc (size_t, size_t)
  __attribute__ ((weak));
extern void *__porting_backend_tcmalloc_calloc (size_t, size_t)
  __attribute__ ((weak));
extern void *__porting_backend_jemalloc_memalign (size_t, size_t)
  __attribute__ ((weak));
extern void *__porting_backend_tcmalloc_memalign (size_t, size_t)
  __attribute__ ((weak));
extern int __porting_backend_jemalloc_free (void *) __attribute__ ((weak));
extern int __porting_backend_tcmalloc_free (void *) __attribute__ ((weak));

void *
__porting_jemalloc_malloc (size_t bytes)
{
  if (__porting_backend_jemalloc_malloc != 0)
    return __porting_backend_jemalloc_malloc (bytes);
  return 0;
}

void *
__porting_tcmalloc_malloc (size_t bytes)
{
  if (__porting_backend_tcmalloc_malloc != 0)
    return __porting_backend_tcmalloc_malloc (bytes);
  return 0;
}

void *
__porting_jemalloc_realloc (void *oldmem, size_t bytes)
{
  if (__porting_backend_jemalloc_realloc != 0)
    return __porting_backend_jemalloc_realloc (oldmem, bytes);
  return 0;
}

void *
__porting_tcmalloc_realloc (void *oldmem, size_t bytes)
{
  if (__porting_backend_tcmalloc_realloc != 0)
    return __porting_backend_tcmalloc_realloc (oldmem, bytes);
  return 0;
}

void *
__porting_jemalloc_calloc (size_t n, size_t elem_size)
{
  if (__porting_backend_jemalloc_calloc != 0)
    return __porting_backend_jemalloc_calloc (n, elem_size);
  return 0;
}

void *
__porting_tcmalloc_calloc (size_t n, size_t elem_size)
{
  if (__porting_backend_tcmalloc_calloc != 0)
    return __porting_backend_tcmalloc_calloc (n, elem_size);
  return 0;
}

void *
__porting_jemalloc_memalign (size_t alignment, size_t bytes)
{
  if (__porting_backend_jemalloc_memalign != 0)
    return __porting_backend_jemalloc_memalign (alignment, bytes);
  return 0;
}

void *
__porting_tcmalloc_memalign (size_t alignment, size_t bytes)
{
  if (__porting_backend_tcmalloc_memalign != 0)
    return __porting_backend_tcmalloc_memalign (alignment, bytes);
  return 0;
}

int
__porting_jemalloc_free (void *mem)
{
  if (__porting_backend_jemalloc_free != 0)
    return __porting_backend_jemalloc_free (mem);
  return 0;
}

int
__porting_tcmalloc_free (void *mem)
{
  if (__porting_backend_tcmalloc_free != 0)
    return __porting_backend_tcmalloc_free (mem);
  return 0;
}
