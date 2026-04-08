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

The codebase is now in a "just-before-backend-port" state:

- glibc-side boundary and hook scaffolding is ready
- actual jemalloc/tcmalloc backend dispatch is not connected yet

## Next step (intentionally not done yet)

- Introduce real backend bridge wiring for selected lane
- Keep ABI/lock/sysdeps/error-path invariants intact while enabling controlled dispatch
