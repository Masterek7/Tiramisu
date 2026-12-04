// tiramisu/src/trt/bridge_kernel32_prims.cpp
// kernel32/ntdll leaf primitives with no runtime state: the Interlocked*
// family and the Rtl*Memory exports. Split out of bridge_kernel32.cpp (which
// still owns the export table, k_kernel32_fns) so that file can keep
// shrinking along API-family lines; declarations in bridge_kernel32_prims.h.
#include "bridge_kernel32_prims.h"

#include <string.h>

// ---- Sprint 1 gap batch: interlocked primitives (master prompt 1B) -------
// Win32 signed semantics: InterlockedIncrement/Decrement return the NEW
// value; InterlockedExchangeAdd/Exchange/CompareExchange return the OLD.
// Windows 'volatile long*' is a 32-bit target and 'volatile __int64*' is
// 64-bit — fixed-width i32/i64 keeps both the ms_abi guest and the host
// honest, and __atomic builtins give the required full-barrier semantics.
i32 TRT_STDCALL trt_InterlockedIncrement(volatile i32* v) {
  return __atomic_add_fetch(v, 1, __ATOMIC_SEQ_CST);
}
i32 TRT_STDCALL trt_InterlockedDecrement(volatile i32* v) {
  return __atomic_sub_fetch(v, 1, __ATOMIC_SEQ_CST);
}
i32 TRT_STDCALL trt_InterlockedExchangeAdd(volatile i32* v, i32 add) {
  return __atomic_fetch_add(v, add, __ATOMIC_SEQ_CST);
}
i32 TRT_STDCALL trt_InterlockedExchange(volatile i32* v, i32 value) {
  return __atomic_exchange_n(v, value, __ATOMIC_SEQ_CST);
}
i32 TRT_STDCALL trt_InterlockedCompareExchange(volatile i32* dest, i32 exch,
                                               i32 comparand) {
  i32 expected = comparand;
  __atomic_compare_exchange_n(dest, &expected, exch, false,
                              __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
  return expected;  // the OLD value, Windows convention
}
i64 TRT_STDCALL trt_InterlockedIncrement64(volatile i64* v) {
  return __atomic_add_fetch(v, 1, __ATOMIC_SEQ_CST);
}
i64 TRT_STDCALL trt_InterlockedDecrement64(volatile i64* v) {
  return __atomic_sub_fetch(v, 1, __ATOMIC_SEQ_CST);
}
i64 TRT_STDCALL trt_InterlockedExchangeAdd64(volatile i64* v, i64 add) {
  return __atomic_fetch_add(v, add, __ATOMIC_SEQ_CST);
}
i64 TRT_STDCALL trt_InterlockedCompareExchange64(volatile i64* dest, i64 exch,
                                                 i64 comparand) {
  i64 expected = comparand;
  __atomic_compare_exchange_n(dest, &expected, exch, false,
                              __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
  return expected;
}

// ---- Sprint 1 gap batch: Rtl memory primitives (master prompt 1C) --------
// winnt.h defines CopyMemory/ZeroMemory/FillMemory as macros that expand to
// these Rtl names; ntdll + kernel32 carry the Rtl names as real exports, so
// GetProcAddress(kernel32, "RtlCopyMemory") must bind too. All VOID.
void TRT_STDCALL trt_RtlCopyMemory(void* dst, const void* src, u64 n) {
  memcpy(dst, src, (size_t)n);
}
void TRT_STDCALL trt_RtlMoveMemory(void* dst, const void* src, u64 n) {
  memmove(dst, src, (size_t)n);
}
void TRT_STDCALL trt_RtlZeroMemory(void* dst, u64 n) {
  memset(dst, 0, (size_t)n);
}
void TRT_STDCALL trt_RtlFillMemory(void* dst, u64 n, u8 fill) {
  memset(dst, (int)fill, (size_t)n);
}
