# Vendor allocator linking (ModuledMalloc / bridge `native` mode)

This doc is for **experimenters** wiring optional jemalloc/tcmalloc symbols into the
same link unit as `libc.so` so weak references in `malloc/porting_backend_bridge.c`
resolve. Default glibc builds are unchanged.

## Prerequisites

- Working glibc build flow per `INSTALL` (out-of-tree build directory).
- Bridge providers use **`GLIBC_PORTING_*_PROVIDER=native`** (see `PORTING_PREP_STATUS.md`).
- Understand that loading two malloc implementations incorrectly can corrupt memory.
  Prefer **static PIC archives** and controlled test harnesses first.

## Mechanism

`Makerules` links `libc.so` with `LDLIBS-c.so` appended to the shared link line.
You override or extend this from the **build directory** via `configparms`
(see top-level `INSTALL`: *"create a `configparms` in your build directory"*).

Example variable (already wired in upstream `Makerules`):

- `LDLIBS-c.so` — extra `.a`/`-l` arguments consumed when linking `libc.so`.

Copy lines from `malloc/configparms.porting.example` into your **build directory**
`configparms`, using **absolute paths** to vendor archives.

## jemalloc (typical)

1. Build jemalloc as **PIC static** with the public prefix you intend to match
   (`je_malloc`, etc.). Your object must export the same symbols the bridge weak-imports.
   For the in-tree jemalloc copy used during the 2026-05 Phase 7 experiment,
   the working configuration was:

   ```sh
   ./autogen.sh \
     --prefix=/home/sebuns/workspace/ModuledMalloc/works/porting-20260408-clean/jemalloc/build-porting-install \
     --with-jemalloc-prefix=je_ \
     --disable-shared \
     --enable-static \
     --disable-cxx \
     --disable-stats \
     --disable-prof \
     --disable-dss \
     --with-version=VERSION \
     je_cv_pthread_atfork=no
   make -j4
   ```

   Notes from the experiment:
   - `je_cv_pthread_atfork=no` avoids pulling `pthread_atfork` into the `libc.so`
     link unit.
   - `--disable-stats` is not enough by itself for this checkout: `src/jemalloc.c`
     also needed the stats-print atexit registration guarded as
     `config_stats && opt_stats_print` so `libjemalloc_pic.a` had no `atexit`
     undefined reference.
   - Confirm before linking:

     ```sh
     nm -u --print-file-name lib/libjemalloc_pic.a | grep -E 'atexit|pthread_atfork'
     nm -g --defined-only lib/libjemalloc_pic.a \
       | grep -E ' T je_(malloc|free|realloc|calloc|memalign|aligned_alloc)$'
     ```

2. Add to build-dir `configparms`:

   ```makefile
   JEMALLOC_PIC_A := /absolute/path/to/libjemalloc_pic.a
   LDLIBS-c.so += -Wl,--whole-archive $(JEMALLOC_PIC_A) -Wl,--no-whole-archive
   ```

   `--whole-archive` pulls archive members even if “unreferenced” from libc’s POV,
   which matters for allocator entrypoints used only via weak aliases.

3. Rebuild libc; run your Phase 5 / smaller smoke tests before wider QA.
   If `configparms` is changed after `libc.so` already exists, force a relink
   through normal make dependencies (for example by touching `build-step*/libc_pic.os`
   and rerunning `make -C build-step*`).

   The 2026-05 Phase 7 jemalloc native-link experiment additionally verified:
   - `nm -D build-step12/libc.so` did not dynamically export `je_*` or
     `__porting*` symbols.
   - `readelf -d build-step12/libc.so` did not add a jemalloc `DT_NEEDED`.
   - default hook-off smoke and jemalloc native-lane smoke passed.
   - fork/thread smoke passed in both default and jemalloc native-lane modes.
   - `TIMEOUTFACTOR=10 make -C build-step12 subdirs=malloc check` completed with
     `361 PASS`; without the larger timeout,
     `malloc/tst-malloc-too-large-malloc-hugetlb2` timed out in WSL.
   - `malloc/porting_native_stress_smoke.c` passed repeated manual stress runs
     in default hook-off mode and jemalloc native mode, both with and without
     `GLIBC_PORTING_SELFTEST=1`.

## tcmalloc

Upstream tcmalloc C++ internals expose `TCMallocInternalMalloc` etc. (`tcmalloc.cc`).
Linking often requires **C++ runtime** and compatible ABIs — treat as **research-grade**
inside `libc.so`. Prefer out-of-process or `dlopen` test harnesses unless you own the
full toolchain story.

The 2026-05 tcmalloc native preflight used Bazelisk with the upstream CI-pinned
Bazel version:

```sh
USE_BAZEL_VERSION=8.5.1 bazelisk build //tcmalloc:tcmalloc_internal_methods_only
```

Notes from that preflight:
- Ubuntu `bazel-bootstrap` 4.2.3 did not recognize this checkout as a workspace
  because it is `MODULE.bazel`/Bzlmod based.
- Bazelisk defaulted to Bazel 9.1.0, but this failed during analysis in
  protobuf/rules_cc toolchain setup. The tcmalloc CI scripts pin Bazel 8.5.1,
  and `USE_BAZEL_VERSION=8.5.1` built the target successfully.
- `bazel-bin/tcmalloc/libtcmalloc_internal_methods_only.lo` defines the bridge
  entrypoints:
  `TCMallocInternalMalloc`, `TCMallocInternalFree`,
  `TCMallocInternalRealloc`, `TCMallocInternalCalloc`, and
  `TCMallocInternalMemalign`.
- A direct Bazel smoke under `//tcmalloc/porting_tools` linked and ran against
  `//tcmalloc:tcmalloc_internal_methods_only`, confirming those internal methods
  are callable outside tcmalloc's own tests.
- The direct smoke binary did not export public `malloc`, `free`, `realloc`,
  `calloc`, or `memalign` aliases, which makes `tcmalloc_internal_methods_only`
  the right native-provider candidate for the bridge.
- The same binary still had dynamic dependencies on `libstdc++.so.6`,
  `libgcc_s.so.1`, and `libm.so.6`; this is the major blocker for direct
  `libc.so` inclusion. Treat glibc linking as blocked until the C++ runtime and
  dependency-closure policy is explicitly solved.

Current path decision:
- Direct tcmalloc inclusion into `libc.so` is blocked for the current candidate.
- `--whole-archive` is required to pull archive members because the bridge uses
  weak references, but doing so exposes unresolved C++ runtime, Abseil, and
  tcmalloc-internal dependencies.
- The selected next experiment is a controlled DSO/dlopen-style shim outside the
  `libc.so` link unit. Treat this as test-only until an external harness proves
  allocation, free, realloc, calloc, memalign, fork, and thread behavior.
- Do not add a default `DT_NEEDED` dependency from glibc to tcmalloc in this
  phase.

## Symbol/version script

Adding new DT_NEEDED dependencies or exporting extra symbols may conflict with distro
`libc.map` / ABI baselines. Expect to adjust version scripts and policy — not covered here.

## See also

- `malloc/PORTING_PREP_STATUS.md` — runtime env matrix.
- `malloc/configparms.porting.example` — paste-ready comments.
- `artifacts/auto-run-20260421/phase-7-next-native-wiring.md` — phase checklist.
