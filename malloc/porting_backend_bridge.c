/* Pre-port bridge symbol providers.
   These placeholders intentionally return NULL until real allocator backend
   wiring lands. */

#include <stddef.h>

void *
__porting_jemalloc_malloc (size_t bytes)
{
  (void) bytes;
  return 0;
}

void *
__porting_tcmalloc_malloc (size_t bytes)
{
  (void) bytes;
  return 0;
}

void *
__porting_jemalloc_realloc (void *oldmem, size_t bytes)
{
  (void) oldmem;
  (void) bytes;
  return 0;
}

void *
__porting_tcmalloc_realloc (void *oldmem, size_t bytes)
{
  (void) oldmem;
  (void) bytes;
  return 0;
}

void *
__porting_jemalloc_calloc (size_t n, size_t elem_size)
{
  (void) n;
  (void) elem_size;
  return 0;
}

void *
__porting_tcmalloc_calloc (size_t n, size_t elem_size)
{
  (void) n;
  (void) elem_size;
  return 0;
}

void *
__porting_jemalloc_memalign (size_t alignment, size_t bytes)
{
  (void) alignment;
  (void) bytes;
  return 0;
}

void *
__porting_tcmalloc_memalign (size_t alignment, size_t bytes)
{
  (void) alignment;
  (void) bytes;
  return 0;
}

int
__porting_jemalloc_free (void *mem)
{
  (void) mem;
  return 0;
}

int
__porting_tcmalloc_free (void *mem)
{
  (void) mem;
  return 0;
}
