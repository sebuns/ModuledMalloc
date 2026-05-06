# GLIBC Porting Prep Status

This document captures the current pre-port state in `works/porting-20260408-clean/glibc`.

## Current state

- A disabled hook gate is wired into:
  - `__libc_malloc`
  - `__libc_free`
  - `__libc_realloc`
  - `__libc_memalign`
  - `__libc_calloc`
- Lane metadata exists for:
  - `PORTING_ALLOCATOR_JEMALLOC`
  - `PORTING_ALLOCATOR_TCMALLOC`
- Boundary assessment, dispatch status, observation collection, and dispatch stubs are present.
- Runtime behavior is unchanged because:
  - hook remains disabled
  - dispatch stub returns null

## What this means

The codebase is now in a "backend-bridge-entry" state:

- glibc-side boundary and hook scaffolding is ready
- backend bridge entry is present via bridge symbols:
  - `__porting_jemalloc_malloc`
  - `__porting_tcmalloc_malloc`
  - `__porting_jemalloc_free`
  - `__porting_tcmalloc_free`
  - `__porting_jemalloc_realloc`
  - `__porting_tcmalloc_realloc`
  - `__porting_jemalloc_memalign`
  - `__porting_tcmalloc_memalign`
  - `__porting_jemalloc_calloc`
  - `__porting_tcmalloc_calloc`
- bridge shim providers now exist in glibc:
  - `malloc/porting_backend_bridge.c`
- shim behavior:
  - if backend symbols are absent, dispatch returns null and behavior remains unchanged
  - if backend symbols are present and return handled values, hook can use bridge path
  - hook path has a reentry guard to prevent recursive bridge dispatch loops
  - jemalloc lane has first concrete in-tree provider mode:
    - `GLIBC_PORTING_JEMALLOC_PROVIDER=passthrough`
    - provider delegates to glibc native `__libc_*` path (wiring validation mode)
  - tcmalloc lane has symmetric passthrough mode:
    - `GLIBC_PORTING_TCMALLOC_PROVIDER=passthrough`
    - provider delegates to glibc native `__libc_*` path (wiring validation mode)
  - bridge hit counters are tracked per lane in shim layer (internal instrumentation)
  - bridge hit counters are queryable/resettable:
    - `__porting_bridge_hits(int lane)` (`lane=1 jemalloc`, `lane=2 tcmalloc`, other=total)
    - `__porting_bridge_hits_reset()`
  - optional one-shot wiring exercise (first `__libc_malloc` entry only):
    - `GLIBC_PORTING_SELFTEST=1` with hook + lane + matching `*_PROVIDER=passthrough`
    - `__porting_bridge_selftest_maybe_run()` (also invoked from `__libc_malloc`)
- if a backend provider later returns non-null, hook path can return bridge result
  (only when `GLIBC_PORTING_ENABLE=1` and allocator lane is active)

## Native provider mode (YOLO slice, weak symbols)

- Set `GLIBC_PORTING_JEMALLOC_PROVIDER=native` (with hook + lane jemalloc) to call
  weak `je_malloc` / `je_free` / `je_realloc` / `je_calloc` / `je_memalign` or
  `je_aligned_alloc` when those symbols resolve at **link** time. If unresolved,
  behavior matches “disabled provider” (NULL) unless `passthrough` is selected instead.
- Set `GLIBC_PORTING_TCMALLOC_PROVIDER=native` to call weak `TCMallocInternal*` entrypoints
  from the tcmalloc tree when linked.
- **Risk:** recursion or double-ownership if vendor malloc and glibc malloc are mixed
  without a single allocator policy. Use only in controlled experiments.

## Next step (build / policy)

- Wire optional jemalloc/tcmalloc **objects or libraries** into the glibc link: primary
  experiment path is **`configparms`** in the **build directory**
  (**`LDLIBS-c.so`** per `Makerules`; see **`malloc/PORTING_VENDOR_LINKING.md`** and
  **`malloc/configparms.porting.example`**). Makefile-level wiring remains optional policy.
- Validate dispatch correctness (malloc/free/realloc/memalign/calloc) under lane switch
  with native symbols **actually** linked.
- Keep ABI/lock/sysdeps/error-path invariants intact while enabling controlled dispatch

## Backend contract reference

- Bridge contract header:
  - `malloc/porting_backend_bridge_contract.h`
- Expected symbols:
  - `__porting_jemalloc_malloc(size_t)`
  - `__porting_tcmalloc_malloc(size_t)`
  - `__porting_jemalloc_free(void *)`
  - `__porting_tcmalloc_free(void *)`
  - `__porting_jemalloc_realloc(void *, size_t)`
  - `__porting_tcmalloc_realloc(void *, size_t)`
  - `__porting_jemalloc_memalign(size_t, size_t)`
  - `__porting_tcmalloc_memalign(size_t, size_t)`
  - `__porting_jemalloc_calloc(size_t, size_t)`
  - `__porting_tcmalloc_calloc(size_t, size_t)`
- Optional backend symbols consumed by shim:
  - `__porting_backend_jemalloc_malloc(size_t)`
  - `__porting_backend_jemalloc_free(void *)`
  - `__porting_backend_jemalloc_realloc(void *, size_t)`
  - `__porting_backend_jemalloc_memalign(size_t, size_t)`
  - `__porting_backend_jemalloc_calloc(size_t, size_t)`
  - `__porting_backend_tcmalloc_malloc(size_t)`
  - `__porting_backend_tcmalloc_free(void *)`
  - `__porting_backend_tcmalloc_realloc(void *, size_t)`
  - `__porting_backend_tcmalloc_memalign(size_t, size_t)`
  - `__porting_backend_tcmalloc_calloc(size_t, size_t)`

## Wiring validation mode

- To validate end-to-end bridge path without replacing allocator internals:
  - `GLIBC_PORTING_ENABLE=1`
  - `GLIBC_PORTING_ALLOCATOR=jemalloc`
  - `GLIBC_PORTING_JEMALLOC_PROVIDER=passthrough`
- In this mode, jemalloc lane bridge symbols are resolved and exercised, but
  allocation behavior still delegates to native glibc allocation functions.
- Equivalent tcmalloc validation mode:
  - `GLIBC_PORTING_ENABLE=1`
  - `GLIBC_PORTING_ALLOCATOR=tcmalloc`
  - `GLIBC_PORTING_TCMALLOC_PROVIDER=passthrough`
- Native weak-symbol mode (requires matching symbols at link time):
  - jemalloc: `GLIBC_PORTING_JEMALLOC_PROVIDER=native`
  - tcmalloc: `GLIBC_PORTING_TCMALLOC_PROVIDER=native`
- Optional: add `GLIBC_PORTING_SELFTEST=1` to run a single malloc/realloc/free/calloc/memalign
  cycle on first allocation; `__porting_bridge_hits` for the active lane should be non-zero
  afterward (passthrough mode resets hits before the cycle).
