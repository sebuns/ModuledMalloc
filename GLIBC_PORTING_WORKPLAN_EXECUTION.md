# GLIBC Porting Workplan Execution (Clean Stack)

This file tracks the clean commit stack in `works/porting-20260408-clean/glibc`.

## Commit stack

1. `chore: create clean baseline snapshot`
   - Fresh baseline after removing upstream git history from copied tree.
2. `step1: add glibc pre-port hook boundary skeleton`
   - Added disabled hook gate and lane skeleton in `__libc_malloc`.
3. `step2: add pre-port boundary checks and dispatch stubs`
   - Added boundary placeholders, dispatch status/stub, and lane naming.
4. `step3: add observation validation helpers and pre-port status doc`
   - Added observation validation helpers and explicit pre-port state document.
5. `step4: document clean commit stack and pre-port boundary`
   - Recorded clean-stack progression and next patch boundary.
6. `step5: add weak-symbol backend bridge entrypoints`
   - Added weak dispatch entrypoints for jemalloc/tcmalloc bridge symbols.
7. `step6: add env-gated hook enable and lane selection`
   - Gated hook by environment and selected lane by environment value.
8. `step7: add backend bridge contract header`
   - Added explicit backend symbol contract header and referenced it in status doc.
9. `step8: add in-tree bridge symbol providers`
   - Added placeholder bridge symbol providers in glibc malloc build path.
10. `step9: wire conditional bridge return path`
   - Added conditional bridge-return path for active lane with non-null backend result.
11. `step11: extend bridge surface to free/realloc/calloc/memalign`
   - Extended bridge contract/providers and added disabled hook entrypoints for
     `__libc_free`, `__libc_realloc`, `__libc_calloc`, and `__libc_memalign`.
12. `step12: add concrete backend shim dispatch`
   - Replaced always-null placeholder behavior with shim dispatch that calls
     optional weak backend symbols when present and safely falls back when absent.
13. `step13: add hook reentry guard for bridge path`
   - Added guard logic to prevent recursive hook re-entry across malloc/free/
     realloc/calloc/memalign bridge entrypoints.
14. `step14: add jemalloc passthrough concrete provider`
   - Added first concrete lane backend provider symbols for jemalloc in
     passthrough mode to validate bridge wiring without changing allocator policy.
15. `step15: add tcmalloc passthrough and lane hit instrumentation`
   - Added symmetric tcmalloc passthrough provider and lane-level bridge hit
     counters for wiring-path observability.
16. `step16: add bridge hit control API`
   - Added query/reset APIs for lane hit counters so validation flows can
     assert bridge traversal without patching allocator logic.
17. `step17: add env-gated bridge selftest hook`
   - `GLIBC_PORTING_SELFTEST=1` with hook + lane + matching passthrough runs a
     one-shot malloc family exercise on first `__libc_malloc` entry (hit
     counters observable via `__porting_bridge_hits`).
18. `step18: add native weak-symbol provider slice (YOLO)`
   - `GLIBC_PORTING_*_PROVIDER=native` dispatches through weak `je_*` (jemalloc)
     and weak `TCMallocInternal*` (tcmalloc) when present at link time; otherwise
     falls back to passthrough or NULL.

## State classification

- Status: backend-wireable (hook gate + lane control + bridge providers + return path)
- Runtime backend wiring:
  - jemalloc: optional native via weak `je_*` (requires link-time symbols)
  - tcmalloc: optional native via weak `TCMallocInternal*` (requires link-time symbols)
- Hook behavior:
  - disabled by default

## Next patch boundary

Experiment path for link-time symbols: **`malloc/PORTING_VENDOR_LINKING.md`**
(build-dir **`configparms`** + **`LDLIBS-c.so`**); Makefile-level integration remains
optional. After a successful libc link with vendor PIC archives or `-l`, rerun Phase 5
and ABI/lock/sysdeps validation under real allocator paths.

## 2026-05-06 handoff validation

- Inherited dirty step18 state and confirmed it is the native weak-symbol provider
  slice plus vendor-linking documentation.
- Build validation: `make -C build-step12` completed successfully.
- Smoke validation under the built libc passed for:
  - default hook-off malloc family path
  - jemalloc passthrough lane with `GLIBC_PORTING_SELFTEST=1`
  - tcmalloc passthrough lane with `GLIBC_PORTING_SELFTEST=1`
- Native allocator linkage remains intentionally unvalidated until a real jemalloc
  or tcmalloc artifact is linked through build-dir `configparms`.

## 2026-05-07 Phase 7 jemalloc native-link experiment

- Built the in-tree jemalloc copy as `lib/libjemalloc_pic.a` with `je_` public
  symbols, static/PIC output, stats/prof/dss disabled, and
  `je_cv_pthread_atfork=no`.
- Link failure loop:
  - First archive resolved into the libc link but failed on `atexit` and
    `pthread_atfork` undefined references.
  - Forcing `je_cv_pthread_atfork=no` removed `pthread_atfork`.
  - Guarding jemalloc's stats-print registration with
    `config_stats && opt_stats_print` removed the remaining `atexit` reference.
- Linked jemalloc into `build-step12/libc.so` through build-dir `configparms`:
  - `LDLIBS-c.so += -Wl,--whole-archive /home/sebuns/workspace/ModuledMalloc/works/porting-20260408-clean/jemalloc/lib/libjemalloc_pic.a -Wl,--no-whole-archive`
- Validation:
  - `make -C build-step12` completed successfully.
  - `nm build-step12/libc.so` shows local `je_malloc`, `je_free`,
    `je_realloc`, `je_calloc`, `je_memalign`, and `je_aligned_alloc`.
  - `nm -D build-step12/libc.so` shows no dynamic `je_*` or `__porting*`
    exports, and `readelf -d build-step12/libc.so` still only reports
    `ld-linux-x86-64.so.2` as `DT_NEEDED`.
  - Smoke passed with default hook-off path.
  - Smoke passed with `GLIBC_PORTING_ENABLE=1`,
    `GLIBC_PORTING_ALLOCATOR=jemalloc`,
    `GLIBC_PORTING_JEMALLOC_PROVIDER=native`, and
    `GLIBC_PORTING_SELFTEST=1`.
  - Fork/thread smoke passed with default hook-off path and with the jemalloc
    native lane enabled.
  - `TIMEOUTFACTOR=10 make -C build-step12 subdirs=malloc check` completed with
    `361 PASS`.
  - Added `malloc/porting_native_stress_smoke.c` as a manual stress smoke for
    constructor-time allocation, pthread allocation churn, fork child allocation,
    standalone child-mode allocation, `realloc`, `calloc`, and aligned allocation.
    Built with:
    `gcc -O2 -Wall -Wextra -pthread malloc/porting_native_stress_smoke.c -o /tmp/porting_native_stress_smoke`.
  - The manual stress smoke passed 10 repeated runs each for:
    - default hook-off parent and child modes
    - jemalloc native parent and child modes with `GLIBC_PORTING_SELFTEST=1`
    - jemalloc native parent and child modes without `GLIBC_PORTING_SELFTEST`
- Test note: with the default 20 second test timeout,
  `malloc/tst-malloc-too-large-malloc-hugetlb2` timed out under WSL. Re-running
  the same test with `TIMEOUTFACTOR=10` passed in about 46 seconds, so this is
  tracked as an environment/runtime-duration issue rather than an allocator
  correctness failure.
- Remaining risk: this is still a controlled link/smoke/subset experiment, not
  a full allocator-policy proof. Full glibc test coverage, sanitizer-style
  stress, and tcmalloc native linking remain open.

## 2026-05-07 tcmalloc native preflight

- Confirmed that the tcmalloc checkout is Bzlmod based (`MODULE.bazel`) and
  needs Bazelisk or a modern Bazel; Ubuntu `bazel-bootstrap` 4.2.3 reports
  `bazel no_version` and does not recognize the checkout as a workspace.
- Bazelisk works when pinned to the tcmalloc CI version:
  `USE_BAZEL_VERSION=8.5.1`.
- `USE_BAZEL_VERSION=8.5.1 bazelisk build //tcmalloc:tcmalloc_internal_methods_only`
  completed successfully.
- `bazel-bin/tcmalloc/libtcmalloc_internal_methods_only.lo` defines all bridge
  weak-reference targets:
  - `TCMallocInternalMalloc`
  - `TCMallocInternalFree`
  - `TCMallocInternalRealloc`
  - `TCMallocInternalCalloc`
  - `TCMallocInternalMemalign`
- Added a small direct Bazel smoke in the tcmalloc workspace
  (`//tcmalloc/porting_tools:tcmalloc_internal_direct_smoke`) and verified it
  links and runs against `//tcmalloc:tcmalloc_internal_methods_only`.
- Symbol/ABI preflight:
  - The smoke binary exposes the `TCMallocInternal*` methods.
  - It does not expose public `malloc`, `free`, `realloc`, `calloc`, or
    `memalign` aliases, so `tcmalloc_internal_methods_only` is the best native
    bridge candidate found so far.
  - `ldd` still reports dynamic dependencies on `libstdc++.so.6`,
    `libgcc_s.so.1`, and `libm.so.6`.
- Current conclusion: tcmalloc native symbol availability is validated outside
  glibc, but direct `libc.so` inclusion is blocked on an explicit C++ runtime
  and dependency-closure policy.

## 2026-05-12 tcmalloc native libc-link experiment

- Created a separate glibc build directory:
  `build-tcmalloc-native`.
- Configured it with the same baseline options as `build-step12`:
  `../configure --disable-sanity-checks --prefix=/usr`.
- First `configparms` attempt added
  `bazel-bin/tcmalloc/libtcmalloc_internal_methods_only.lo` directly to
  `LDLIBS-c.so`.
  - `make -C build-tcmalloc-native` completed successfully.
  - Inspection showed `TCMallocInternal*` remained weak undefined in
    `build-tcmalloc-native/libc.so`.
  - Reason: the Bazel `.lo` is an ar archive, and weak references do not pull
    archive members without `--whole-archive`.
- Second attempt changed build-dir `configparms` to:
  `LDLIBS-c.so += -Wl,--whole-archive $(TCMALLOC_INTERNAL_METHODS_LO) -Wl,--no-whole-archive`.
  - Forced a relink by touching `build-tcmalloc-native/libc_pic.os`.
  - `make -C build-tcmalloc-native` failed at `libc.so` link, as expected.
  - Representative unresolved references:
    - C++ runtime: `std::__throw_bad_array_new_length`,
      `std::__throw_bad_alloc`, `operator new(unsigned long)`,
      `__gxx_personality_v0`, C++ RTTI/vtable symbols.
    - Abseil: `absl::lts_20260107::str_format_internal::SnprintF`,
      `FormatUntyped`, and related formatting helpers.
    - tcmalloc internals: e.g. `tcmalloc::tcmalloc_internal::Arena::Alloc`.
- Current conclusion:
  - Direct `libc.so` inclusion of the current
    `tcmalloc_internal_methods_only` archive is blocked by incomplete
    dependency closure and C++ runtime policy.
  - `--whole-archive` is required for any archive-based tcmalloc candidate
    because the bridge references are weak.
  - The next useful tcmalloc path is either a deliberately flattened static
    dependency closure with explicit C++ runtime policy, or a non-libc-contained
    provider strategy such as a controlled DSO/dlopen shim.

## 2026-05-14 tcmalloc path decision

- Decision: stop treating direct tcmalloc inclusion into `libc.so` as the next
  implementation path.
- Rationale:
  - `--whole-archive` is required for archive-based candidates because bridge
    references are weak.
  - Once archive members are pulled in, the current tcmalloc candidate requires
    an unresolved C++ runtime, Abseil formatting helpers, and additional
    tcmalloc internal dependency closure.
  - Pulling that dependency set directly into `libc.so` remains too risky
    without an explicit ABI, loader, exception/runtime, and dependency policy.
- Selected next path: controlled non-libc-contained provider experiment.
  - First target: external DSO/dlopen-style shim harness.
  - The shim owns tcmalloc and its C++ dependency closure outside `libc.so`.
  - No default glibc build should gain a new `DT_NEEDED` dependency.
  - glibc-side `dlopen` integration is deferred until an external shim harness
    proves the provider boundary.
- Planning reference:
  `docs/superpowers/specs/2026-05-14-tcmalloc-dso-shim-design.md`.
