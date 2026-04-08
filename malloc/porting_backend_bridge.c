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
