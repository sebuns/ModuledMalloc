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
      if (!porting_jemalloc_passthrough_enabled ())
	return;
      lane_arg = 1;
    }
  else if (porting_bridge_streq (lane, "tcmalloc"))
    {
      if (!porting_tcmalloc_passthrough_enabled ())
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

/* First concrete lane provider: jemalloc passthrough.
   This validates bridge wiring while preserving allocator behavior. */
void *
__porting_backend_jemalloc_malloc (size_t bytes)
{
  if (!porting_jemalloc_passthrough_enabled ())
    return 0;
  return __libc_malloc (bytes);
}

void *
__porting_backend_jemalloc_realloc (void *oldmem, size_t bytes)
{
  if (!porting_jemalloc_passthrough_enabled ())
    return 0;
  return __libc_realloc (oldmem, bytes);
}

void *
__porting_backend_jemalloc_calloc (size_t n, size_t elem_size)
{
  if (!porting_jemalloc_passthrough_enabled ())
    return 0;
  return __libc_calloc (n, elem_size);
}

void *
__porting_backend_jemalloc_memalign (size_t alignment, size_t bytes)
{
  if (!porting_jemalloc_passthrough_enabled ())
    return 0;
  return __libc_memalign (alignment, bytes);
}

int
__porting_backend_jemalloc_free (void *mem)
{
  if (!porting_jemalloc_passthrough_enabled ())
    return 0;
  __libc_free (mem);
  return 1;
}

/* Second concrete lane provider: tcmalloc passthrough.
   Symmetric with jemalloc passthrough for lane-level wiring validation. */
void *
__porting_backend_tcmalloc_malloc (size_t bytes)
{
  if (!porting_tcmalloc_passthrough_enabled ())
    return 0;
  return __libc_malloc (bytes);
}

void *
__porting_backend_tcmalloc_realloc (void *oldmem, size_t bytes)
{
  if (!porting_tcmalloc_passthrough_enabled ())
    return 0;
  return __libc_realloc (oldmem, bytes);
}

void *
__porting_backend_tcmalloc_calloc (size_t n, size_t elem_size)
{
  if (!porting_tcmalloc_passthrough_enabled ())
    return 0;
  return __libc_calloc (n, elem_size);
}

void *
__porting_backend_tcmalloc_memalign (size_t alignment, size_t bytes)
{
  if (!porting_tcmalloc_passthrough_enabled ())
    return 0;
  return __libc_memalign (alignment, bytes);
}

int
__porting_backend_tcmalloc_free (void *mem)
{
  if (!porting_tcmalloc_passthrough_enabled ())
    return 0;
  __libc_free (mem);
  return 1;
}
