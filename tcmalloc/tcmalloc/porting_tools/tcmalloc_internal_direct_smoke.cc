#include <stddef.h>
#include <stdint.h>
#include <string.h>

extern "C" void *TCMallocInternalMalloc (size_t) noexcept;
extern "C" void TCMallocInternalFree (void *) noexcept;
extern "C" void *TCMallocInternalRealloc (void *, size_t) noexcept;
extern "C" void *TCMallocInternalCalloc (size_t, size_t) noexcept;
extern "C" void *TCMallocInternalMemalign (size_t, size_t) noexcept;

int
main ()
{
  void *p = TCMallocInternalMalloc (64);
  if (p == 0)
    return 1;
  memset (p, 0x5a, 64);

  p = TCMallocInternalRealloc (p, 256);
  if (p == 0)
    return 2;

  void *c = TCMallocInternalCalloc (8, 32);
  if (c == 0)
    return 3;

  void *m = TCMallocInternalMemalign (64, 1024);
  if (m == 0 || (((uintptr_t) m) % 64) != 0)
    return 4;

  TCMallocInternalFree (m);
  TCMallocInternalFree (c);
  TCMallocInternalFree (p);
  return 0;
}
