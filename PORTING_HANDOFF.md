# GLIBC Malloc Porting Handoff

작성일: 2026-05-19
대상 디렉토리: `works/porting-20260408-clean/glibc`

이 문서는 이 디렉토리만 별도 git repo로 공유할 때, 다른 에이전트가 현재
작업의 맥락과 다음 액션을 빠르게 파악하도록 정리한 handoff 문서다.

## 1. 전체 프로젝트 요약

목표는 glibc 기본 malloc 동작을 기본값으로 유지하면서, 환경변수로 opt-in한
실험 경로에서 jemalloc 또는 tcmalloc backend를 선택적으로 연결할 수 있는지
검증하는 것이다.

현재 glibc 쪽 구조는 `backend-wireable` 상태다.

- `__libc_malloc`, `__libc_free`, `__libc_realloc`, `__libc_calloc`,
  `__libc_memalign` 경로에 hook gate가 들어가 있다.
- hook은 기본적으로 비활성화되어 있으므로 default glibc allocator 동작은
  바뀌지 않는다.
- `GLIBC_PORTING_ENABLE=1`로 bridge를 켜고,
  `GLIBC_PORTING_ALLOCATOR=jemalloc|tcmalloc`으로 lane을 선택한다.
- provider mode는 `GLIBC_PORTING_JEMALLOC_PROVIDER` 또는
  `GLIBC_PORTING_TCMALLOC_PROVIDER`로 제어한다.
  - `passthrough`: bridge 배선만 검증하고 실제 allocation은 glibc `__libc_*`
    경로로 위임한다.
  - `native`: link-time에 resolve된 약한 vendor symbol로 dispatch한다.
- 재진입 방지 guard, lane별 hit counter, hit query/reset API,
  `GLIBC_PORTING_SELFTEST=1` 기반 one-shot bridge selftest가 있다.

핵심 구현/문서 파일:

- `malloc/porting_backend_bridge.c`
- `malloc/porting_backend_bridge_contract.h`
- `malloc/PORTING_PREP_STATUS.md`
- `malloc/PORTING_VENDOR_LINKING.md`
- `GLIBC_PORTING_WORKPLAN_EXECUTION.md`

## 2. 진행된 작업

### Bridge 및 hook infrastructure

- clean baseline 이후 step1~step18까지 clean commit stack으로 정리되어 있다.
- malloc-family entrypoint에 disabled hook boundary를 추가했다.
- jemalloc/tcmalloc lane metadata, env-gated enable, lane selection, bridge
  contract, bridge providers, conditional return path를 추가했다.
- `free`, `realloc`, `calloc`, `memalign`까지 bridge surface를 확장했다.
- backend symbol이 없거나 provider가 값을 처리하지 못하면 기존 glibc 경로로
  fallback한다.
- bridge recursion을 막기 위한 reentry guard가 들어가 있다.
- lane별 bridge hit counter와 reset/query API를 추가했다.
- `GLIBC_PORTING_SELFTEST=1`을 통해 첫 malloc 진입 시 malloc-family bridge
  wiring을 one-shot으로 검증할 수 있다.

### Passthrough validation

- jemalloc passthrough provider와 tcmalloc passthrough provider를 추가했다.
- default hook-off path, jemalloc passthrough lane, tcmalloc passthrough lane
  smoke가 통과한 상태로 기록되어 있다.

### jemalloc native-link experiment

- in-tree jemalloc copy를 `je_` prefixed static PIC archive로 빌드했다.
- `build-step12/configparms`의 `LDLIBS-c.so`에
  `libjemalloc_pic.a`를 `--whole-archive`로 추가해 `libc.so` link unit에
  포함했다.
- 초기 link blocker였던 `pthread_atfork`는 `je_cv_pthread_atfork=no`로,
  `atexit`은 jemalloc stats-print registration guard로 제거했다.
- 검증 결과:
  - `make -C build-step12` 성공
  - default hook-off smoke 성공
  - jemalloc native lane smoke 성공
  - fork/thread smoke 성공
  - `nm -D build-step12/libc.so` 기준 `je_*` 및 `__porting*` 동적 export 없음
  - `readelf -d build-step12/libc.so` 기준 jemalloc `DT_NEEDED` 추가 없음
  - `TIMEOUTFACTOR=10 make -C build-step12 subdirs=malloc check` 결과 `361 PASS`
  - `malloc/porting_native_stress_smoke.c` manual stress smoke 반복 실행 성공

주의: 이는 controlled link/smoke/subset 실험 성공이지, 전체 allocator policy
전환 완료가 아니다.

### tcmalloc native preflight 및 direct libc-link decision

- tcmalloc checkout은 Bzlmod 기반이라 Bazelisk 또는 modern Bazel이 필요하다.
- `USE_BAZEL_VERSION=8.5.1 bazelisk build //tcmalloc:tcmalloc_internal_methods_only`
  로 `TCMallocInternal*` entrypoint 후보를 빌드할 수 있음을 확인했다.
- direct Bazel smoke로 `TCMallocInternalMalloc`, `TCMallocInternalFree`,
  `TCMallocInternalRealloc`, `TCMallocInternalCalloc`,
  `TCMallocInternalMemalign` 호출 가능성을 확인했다.
- 해당 binary는 `libstdc++.so.6`, `libgcc_s.so.1`, `libm.so.6` 동적 의존성을
  갖는다.
- `build-tcmalloc-native`에서 glibc `libc.so` 직접 포함 실험을 수행했다.
  - archive를 단순히 `LDLIBS-c.so`에 추가하면 weak reference 때문에 archive
    member가 pull되지 않아 `TCMallocInternal*`가 weak undefined로 남았다.
  - `--whole-archive`를 적용하면 link가 진행되지만 C++ runtime, Abseil,
    tcmalloc internal dependency closure unresolved reference로 실패했다.
- 현재 결정:
  - tcmalloc direct `libc.so` inclusion은 다음 구현 경로로 보지 않는다.
  - 명시적인 ABI, loader, exception/runtime, dependency policy 없이 C++
    dependency set을 `libc.so`에 직접 끌어들이지 않는다.
  - 다음 경로는 controlled non-libc-contained provider experiment다.
  - 첫 대상은 external DSO/dlopen-style shim harness다.
  - glibc-side `dlopen` 통합은 external shim harness가 provider boundary를
    증명한 뒤 별도로 검토한다.

## 3. 앞으로 해야 할 작업

우선순위는 tcmalloc DSO shim harness를 glibc 밖에서 검증하는 것이다.

1. tcmalloc repo 쪽 `tcmalloc/porting_tools`를 정리한다.
   - 기존 untracked direct smoke target을 정식 commit 대상으로 만든다.
   - `TCMallocInternal*`를 감싸는 test-only C ABI shim DSO를 추가한다.
   - shim export 후보:
     - `PortingTcmallocMalloc`
     - `PortingTcmallocFree`
     - `PortingTcmallocRealloc`
     - `PortingTcmallocCalloc`
     - `PortingTcmallocMemalign`
2. external `dlopen` smoke harness를 추가한다.
   - shim path를 인자로 받아 `dlopen(RTLD_NOW | RTLD_LOCAL)` 한다.
   - 모든 C ABI export를 `dlsym`으로 resolve한다.
   - malloc/free/realloc/calloc/memalign, aligned allocation, thread churn,
     fork child allocation을 검증한다.
   - shim 없음, symbol 없음, allocation 실패는 fail closed로 처리한다.
3. shim artifact를 inspect한다.
   - `nm -D --defined-only`로 `PortingTcmalloc*` export 확인
   - `ldd` 및 `readelf -d`로 dependency closure 확인
   - C++ runtime/Abseil/tcmalloc dependency는 shim 쪽에 머물러야 하며,
     glibc `libc.so` default build에 새 `DT_NEEDED`를 추가하지 않는다.
4. harness 결과를 이 glibc repo 문서에 되돌려 기록한다.
   - `GLIBC_PORTING_WORKPLAN_EXECUTION.md`
   - `malloc/PORTING_VENDOR_LINKING.md`
   - 필요하면 이 handoff 문서
5. 이후 별도 승인 하에 glibc-side DSO provider mode를 설계한다.
   - test-only env var 필요
   - bootstrap 시점, lock/fork semantics, failure behavior, partial ownership
     금지 정책을 먼저 문서화해야 한다.
   - external shim harness가 안정화되기 전에는 glibc 내부에 loader-sensitive
     `dlopen` 코드를 넣지 않는다.

## 공유 전 상태 메모

- tracked 변경은 이 문서 추가뿐이다.
- `build-step12/`와 `build-tcmalloc-native/`는 빌드 산출물 디렉토리이므로
  공유 커밋 대상에서 제외한다.
- 현재 top-level `report.md`는 2026-04-16 기준의 오래된 untracked 보고서다.
  최신 handoff 기준으로는 이 문서를 사용하지 말고
  `GLIBC_PORTING_WORKPLAN_EXECUTION.md`, `malloc/PORTING_VENDOR_LINKING.md`,
  이 문서를 우선 참고한다.
