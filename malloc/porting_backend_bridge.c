/* Pre-port bridge symbol providers.
   These placeholders intentionally return NULL until real allocator backend
   wiring lands. */

#include <stddef.h>
#include <stdlib.h>
#include <malloc.h>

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

extern void *__libc_malloc (size_t);
extern void *__libc_realloc (void *, size_t);
extern void *__libc_calloc (size_t, size_t);
extern void *__libc_memalign (size_t, size_t);
extern void __libc_free (void *);

/* Optional jemalloc public API (default je_ prefix). Weak until a jemalloc
   object is linked into the final link. */
extern void *je_malloc (size_t) __attribute__((weak));
extern void *je_calloc (size_t, size_t) __attribute__((weak));
extern void *je_realloc (void *, size_t) __attribute__((weak));
extern void *je_memalign (size_t, size_t) __attribute__((weak));
extern void *je_aligned_alloc (size_t, size_t) __attribute__((weak));
extern void je_free (void *) __attribute__((weak));

/* Optional tcmalloc internals (libc_override.h). C linkage from tcmalloc.cc. */
extern void *TCMallocInternalMalloc (size_t) __attribute__((weak));
extern void TCMallocInternalFree (void *) __attribute__((weak));
extern void *TCMallocInternalRealloc (void *, size_t) __attribute__((weak));
extern void *TCMallocInternalCalloc (size_t, size_t) __attribute__((weak));
extern void *TCMallocInternalMemalign (size_t, size_t) __attribute__((weak));

static int
porting_bridge_streq (const char *a, const char *b)
{
  if (a == 0 || b == 0)
    return 0;
  while (*a != '\0' && *b != '\0')
    {
      if (*a != *b)
        return 0;
      ++a;
      ++b;
    }
  return *a == '\0' && *b == '\0';
}

static int
porting_jemalloc_passthrough_enabled (void)
{
  const char *v = getenv ("GLIBC_PORTING_JEMALLOC_PROVIDER");
  return porting_bridge_streq (v, "passthrough");
}

static int
porting_tcmalloc_passthrough_enabled (void)
{
  const char *v = getenv ("GLIBC_PORTING_TCMALLOC_PROVIDER");
  return porting_bridge_streq (v, "passthrough");
}

static int
porting_jemalloc_native_enabled (void)
{
  const char *v = getenv ("GLIBC_PORTING_JEMALLOC_PROVIDER");
  return porting_bridge_streq (v, "native");
}

static int
porting_tcmalloc_native_enabled (void)
{
  const char *v = getenv ("GLIBC_PORTING_TCMALLOC_PROVIDER");
  return porting_bridge_streq (v, "native");
}

static unsigned long __porting_bridge_hits_jemalloc;
static unsigned long __porting_bridge_hits_tcmalloc;

unsigned long
__porting_bridge_hits (int lane)
{
  if (lane == 1)
    return __porting_bridge_hits_jemalloc;
  if (lane == 2)
    return __porting_bridge_hits_tcmalloc;
  return __porting_bridge_hits_jemalloc + __porting_bridge_hits_tcmalloc;
}

void
__porting_bridge_hits_reset (void)
{
  __porting_bridge_hits_jemalloc = 0;
  __porting_bridge_hits_tcmalloc = 0;
}

/* One-shot wiring check: with hook + lane + passthrough, public malloc family
   should traverse the bridge (hit counters increase).  Gated by
   GLIBC_PORTING_SELFTEST=1.  */
void
__porting_bridge_selftest_maybe_run (void)
{
  static int done;
  if (done)
    return;
  if (!porting_bridge_streq (getenv ("GLIBC_PORTING_SELFTEST"), "1"))
    return;
  if (!porting_bridge_streq (getenv ("GLIBC_PORTING_ENABLE"), "1"))
    return;
  const char *lane = getenv ("GLIBC_PORTING_ALLOCATOR");
  int lane_arg;
  if (porting_bridge_streq (lane, "jemalloc"))
    {
      if (!porting_jemalloc_passthrough_enabled ()
          && !(porting_jemalloc_native_enabled () && je_malloc))
        return;
      lane_arg = 1;
    }
  else if (porting_bridge_streq (lane, "tcmalloc"))
    {
      if (!porting_tcmalloc_passthrough_enabled ()
          && !(porting_tcmalloc_native_enabled () && TCMallocInternalMalloc))
        return;
      lane_arg = 2;
    }
  else
    return;
  done = 1;
  __porting_bridge_hits_reset ();
  void *p = malloc (64);
  void *q = realloc (p, 128);
  free (q);
  void *r = calloc (1, 32);
  free (r);
  void *s = memalign (16, 64);
  free (s);
  (void) __porting_bridge_hits (lane_arg);
}

void *
__porting_jemalloc_malloc (size_t bytes)
{
  __porting_bridge_hits_jemalloc++;
  if (__porting_backend_jemalloc_malloc != 0)
    return __porting_backend_jemalloc_malloc (bytes);
  return 0;
}

void *
__porting_tcmalloc_malloc (size_t bytes)
{
  __porting_bridge_hits_tcmalloc++;
  if (__porting_backend_tcmalloc_malloc != 0)
    return __porting_backend_tcmalloc_malloc (bytes);
  return 0;
}

void *
__porting_jemalloc_realloc (void *oldmem, size_t bytes)
{
  __porting_bridge_hits_jemalloc++;
  if (__porting_backend_jemalloc_realloc != 0)
    return __porting_backend_jemalloc_realloc (oldmem, bytes);
  return 0;
}

void *
__porting_tcmalloc_realloc (void *oldmem, size_t bytes)
{
  __porting_bridge_hits_tcmalloc++;
  if (__porting_backend_tcmalloc_realloc != 0)
    return __porting_backend_tcmalloc_realloc (oldmem, bytes);
  return 0;
}

void *
__porting_jemalloc_calloc (size_t n, size_t elem_size)
{
  __porting_bridge_hits_jemalloc++;
  if (__porting_backend_jemalloc_calloc != 0)
    return __porting_backend_jemalloc_calloc (n, elem_size);
  return 0;
}

void *
__porting_tcmalloc_calloc (size_t n, size_t elem_size)
{
  __porting_bridge_hits_tcmalloc++;
  if (__porting_backend_tcmalloc_calloc != 0)
    return __porting_backend_tcmalloc_calloc (n, elem_size);
  return 0;
}

void *
__porting_jemalloc_memalign (size_t alignment, size_t bytes)
{
  __porting_bridge_hits_jemalloc++;
  if (__porting_backend_jemalloc_memalign != 0)
    return __porting_backend_jemalloc_memalign (alignment, bytes);
  return 0;
}

void *
__porting_tcmalloc_memalign (size_t alignment, size_t bytes)
{
  __porting_bridge_hits_tcmalloc++;
  if (__porting_backend_tcmalloc_memalign != 0)
    return __porting_backend_tcmalloc_memalign (alignment, bytes);
  return 0;
}

int
__porting_jemalloc_free (void *mem)
{
  __porting_bridge_hits_jemalloc++;
  if (__porting_backend_jemalloc_free != 0)
    return __porting_backend_jemalloc_free (mem);
  return 0;
}

int
__porting_tcmalloc_free (void *mem)
{
  __porting_bridge_hits_tcmalloc++;
  if (__porting_backend_tcmalloc_free != 0)
    return __porting_backend_tcmalloc_free (mem);
  return 0;
}

/* Lane providers: native (weak vendor symbols), else passthrough (__libc_*),
   else disabled (NULL).  "native" only does something when je_* /
   TCMallocInternal* resolve at link time. */

void *
__porting_backend_jemalloc_malloc (size_t bytes)
{
  if (porting_jemalloc_native_enabled () && je_malloc)
    return je_malloc (bytes);
  if (porting_jemalloc_passthrough_enabled ())
    return __libc_malloc (bytes);
  return 0;
}

void *
__porting_backend_jemalloc_realloc (void *oldmem, size_t bytes)
{
  if (porting_jemalloc_native_enabled () && je_realloc)
    return je_realloc (oldmem, bytes);
  if (porting_jemalloc_passthrough_enabled ())
    return __libc_realloc (oldmem, bytes);
  return 0;
}

void *
__porting_backend_jemalloc_calloc (size_t n, size_t elem_size)
{
  if (porting_jemalloc_native_enabled () && je_calloc)
    return je_calloc (n, elem_size);
  if (porting_jemalloc_passthrough_enabled ())
    return __libc_calloc (n, elem_size);
  return 0;
}

void *
__porting_backend_jemalloc_memalign (size_t alignment, size_t bytes)
{
  if (porting_jemalloc_native_enabled ())
    {
      if (je_memalign)
        return je_memalign (alignment, bytes);
      if (je_aligned_alloc)
        return je_aligned_alloc (alignment, bytes);
    }
  if (porting_jemalloc_passthrough_enabled ())
    return __libc_memalign (alignment, bytes);
  return 0;
}

int
__porting_backend_jemalloc_free (void *mem)
{
  if (porting_jemalloc_native_enabled () && je_free)
    {
      je_free (mem);
      return 1;
    }
  if (porting_jemalloc_passthrough_enabled ())
    {
      __libc_free (mem);
      return 1;
    }
  return 0;
}

void *
__porting_backend_tcmalloc_malloc (size_t bytes)
{
  if (porting_tcmalloc_native_enabled () && TCMallocInternalMalloc)
    return TCMallocInternalMalloc (bytes);
  if (porting_tcmalloc_passthrough_enabled ())
    return __libc_malloc (bytes);
  return 0;
}

void *
__porting_backend_tcmalloc_realloc (void *oldmem, size_t bytes)
{
  if (porting_tcmalloc_native_enabled () && TCMallocInternalRealloc)
    return TCMallocInternalRealloc (oldmem, bytes);
  if (porting_tcmalloc_passthrough_enabled ())
    return __libc_realloc (oldmem, bytes);
  return 0;
}

void *
__porting_backend_tcmalloc_calloc (size_t n, size_t elem_size)
{
  if (porting_tcmalloc_native_enabled () && TCMallocInternalCalloc)
    return TCMallocInternalCalloc (n, elem_size);
  if (porting_tcmalloc_passthrough_enabled ())
    return __libc_calloc (n, elem_size);
  return 0;
}

void *
__porting_backend_tcmalloc_memalign (size_t alignment, size_t bytes)
{
  if (porting_tcmalloc_native_enabled () && TCMallocInternalMemalign)
    return TCMallocInternalMemalign (alignment, bytes);
  if (porting_tcmalloc_passthrough_enabled ())
    return __libc_memalign (alignment, bytes);
  return 0;
}

int
__porting_backend_tcmalloc_free (void *mem)
{
  if (porting_tcmalloc_native_enabled () && TCMallocInternalFree)
    {
      TCMallocInternalFree (mem);
      return 1;
    }
  if (porting_tcmalloc_passthrough_enabled ())
    {
      __libc_free (mem);
      return 1;
    }
  return 0;
}
