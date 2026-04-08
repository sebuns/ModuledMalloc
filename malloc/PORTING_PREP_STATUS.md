# GLIBC Porting Prep Status

This document captures the current pre-port state in `works/porting-20260408-clean/glibc`.

## Current state

- A disabled hook gate is wired into `__libc_malloc`.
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
- backend bridge entry is present via weak symbols:
  - `__porting_jemalloc_malloc`
  - `__porting_tcmalloc_malloc`
- placeholder providers now exist in glibc:
  - `malloc/porting_backend_bridge.c`
- if symbols are absent, dispatch returns null and behavior remains unchanged
- if a backend provider later returns non-null, hook path can return bridge result
  (only when `GLIBC_PORTING_ENABLE=1` and allocator lane is active)

## Next step (intentionally not done yet)

- Replace placeholder providers with real jemalloc/tcmalloc bridge implementations
- Validate dispatch correctness (malloc/free/realloc/memalign/calloc) under lane switch
- Keep ABI/lock/sysdeps/error-path invariants intact while enabling controlled dispatch

## Backend contract reference

- Bridge contract header:
  - `malloc/porting_backend_bridge_contract.h`
- Expected symbols:
  - `__porting_jemalloc_malloc(size_t)`
  - `__porting_tcmalloc_malloc(size_t)`
