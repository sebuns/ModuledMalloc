#ifndef PORTING_ALLOCATOR_BOUNDARY_H
#define PORTING_ALLOCATOR_BOUNDARY_H

#include <stddef.h>
#include <stdlib.h>
#include <malloc/porting_backend_bridge_contract.h>

/* Pre-port boundary model: prepare glibc-side hook surface while keeping
   runtime behavior unchanged until allocator backend integration starts. */
enum porting_allocator_lane
{
  PORTING_ALLOCATOR_NONE = 0,
  PORTING_ALLOCATOR_JEMALLOC = 1,
  PORTING_ALLOCATOR_TCMALLOC = 2
};

enum porting_dispatch_status
{
  PORTING_DISPATCH_DISABLED = 0,
  PORTING_DISPATCH_READY = 1
};

struct porting_hook_observation
{
  enum porting_allocator_lane lane;
  enum porting_dispatch_status dispatch;
};

struct porting_boundary_check_result
{
  int abi_ok;
  int lock_fork_ok;
  int sysdeps_ok;
  int failfast_ok;
};

static __always_inline int
porting_streq (const char *a, const char *b)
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

static __always_inline int
porting_allocator_hook_enabled (void)
{
  const char *v = getenv ("GLIBC_PORTING_ENABLE");
  return porting_streq (v, "1");
}

static __always_inline enum porting_allocator_lane
porting_allocator_selected_lane (void)
{
  const char *v = getenv ("GLIBC_PORTING_ALLOCATOR");
  if (porting_streq (v, "jemalloc"))
    return PORTING_ALLOCATOR_JEMALLOC;
  if (porting_streq (v, "tcmalloc"))
    return PORTING_ALLOCATOR_TCMALLOC;
  return PORTING_ALLOCATOR_NONE;
}

static __always_inline int
porting_allocator_lane_is_active (enum porting_allocator_lane lane)
{
  return lane == PORTING_ALLOCATOR_JEMALLOC
         || lane == PORTING_ALLOCATOR_TCMALLOC;
}

static __always_inline enum porting_dispatch_status
porting_allocator_dispatch_status (enum porting_allocator_lane lane)
{
  if (porting_allocator_lane_is_active (lane))
    return PORTING_DISPATCH_READY;
  return PORTING_DISPATCH_DISABLED;
}

static __always_inline const char *
porting_allocator_lane_name (enum porting_allocator_lane lane)
{
  switch (lane)
    {
    case PORTING_ALLOCATOR_JEMALLOC:
      return "jemalloc";
    case PORTING_ALLOCATOR_TCMALLOC:
      return "tcmalloc";
    case PORTING_ALLOCATOR_NONE:
    default:
      return "none";
    }
}

static __always_inline int
porting_allocator_boundary_assess (enum porting_allocator_lane lane,
                                   struct porting_boundary_check_result *out)
{
  if (out == 0)
    return -1;

  out->abi_ok = 0;
  out->lock_fork_ok = 0;
  out->sysdeps_ok = 0;
  out->failfast_ok = 0;

  return porting_allocator_lane_is_active (lane) ? 0 : -1;
}

static __always_inline void *
porting_allocator_dispatch_stub (enum porting_allocator_lane lane, size_t bytes)
{
  if (lane == PORTING_ALLOCATOR_JEMALLOC && __porting_jemalloc_malloc != 0)
    return __porting_jemalloc_malloc (bytes);

  if (lane == PORTING_ALLOCATOR_TCMALLOC && __porting_tcmalloc_malloc != 0)
    return __porting_tcmalloc_malloc (bytes);

  return 0;
}

static __always_inline void *
porting_allocator_dispatch_realloc_stub (enum porting_allocator_lane lane,
                                         void *oldmem, size_t bytes)
{
  if (lane == PORTING_ALLOCATOR_JEMALLOC && __porting_jemalloc_realloc != 0)
    return __porting_jemalloc_realloc (oldmem, bytes);

  if (lane == PORTING_ALLOCATOR_TCMALLOC && __porting_tcmalloc_realloc != 0)
    return __porting_tcmalloc_realloc (oldmem, bytes);

  return 0;
}

static __always_inline void *
porting_allocator_dispatch_calloc_stub (enum porting_allocator_lane lane,
                                        size_t n, size_t elem_size)
{
  if (lane == PORTING_ALLOCATOR_JEMALLOC && __porting_jemalloc_calloc != 0)
    return __porting_jemalloc_calloc (n, elem_size);

  if (lane == PORTING_ALLOCATOR_TCMALLOC && __porting_tcmalloc_calloc != 0)
    return __porting_tcmalloc_calloc (n, elem_size);

  return 0;
}

static __always_inline void *
porting_allocator_dispatch_memalign_stub (enum porting_allocator_lane lane,
                                          size_t alignment, size_t bytes)
{
  if (lane == PORTING_ALLOCATOR_JEMALLOC && __porting_jemalloc_memalign != 0)
    return __porting_jemalloc_memalign (alignment, bytes);

  if (lane == PORTING_ALLOCATOR_TCMALLOC && __porting_tcmalloc_memalign != 0)
    return __porting_tcmalloc_memalign (alignment, bytes);

  return 0;
}

static __always_inline int
porting_allocator_dispatch_free_stub (enum porting_allocator_lane lane,
                                      void *mem)
{
  if (lane == PORTING_ALLOCATOR_JEMALLOC && __porting_jemalloc_free != 0)
    return __porting_jemalloc_free (mem);

  if (lane == PORTING_ALLOCATOR_TCMALLOC && __porting_tcmalloc_free != 0)
    return __porting_tcmalloc_free (mem);

  return 0;
}

static __always_inline void
porting_allocator_collect_observation (enum porting_allocator_lane lane,
                                       struct porting_hook_observation *obs)
{
  if (obs == 0)
    return;
  obs->lane = lane;
  obs->dispatch = porting_allocator_dispatch_status (lane);
}

static __always_inline int
porting_allocator_dispatch_result_valid (void *ptr)
{
  return ptr != 0;
}

static __always_inline int
porting_allocator_should_return_bridge (enum porting_allocator_lane lane,
                                        void *ptr)
{
  return porting_allocator_lane_is_active (lane)
         && porting_allocator_dispatch_result_valid (ptr);
}

static __always_inline int
porting_allocator_observation_valid (enum porting_allocator_lane lane,
                                     const struct porting_hook_observation *obs)
{
  if (obs == 0)
    return 0;
  return obs->lane == lane
         && obs->dispatch == porting_allocator_dispatch_status (lane);
}

#endif /* PORTING_ALLOCATOR_BOUNDARY_H */
