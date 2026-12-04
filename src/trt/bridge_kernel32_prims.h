// tiramisu/src/trt/bridge_kernel32_prims.h
// Stateless kernel32/ntdll primitives (bridge_kernel32_prims.cpp), bound by
// the kernel32 export table in bridge_kernel32.cpp.
#pragma once
#include "pe.h"

i32 TRT_STDCALL trt_InterlockedIncrement(volatile i32* v);
i32 TRT_STDCALL trt_InterlockedDecrement(volatile i32* v);
i32 TRT_STDCALL trt_InterlockedExchangeAdd(volatile i32* v, i32 add);
i32 TRT_STDCALL trt_InterlockedExchange(volatile i32* v, i32 value);
i32 TRT_STDCALL trt_InterlockedCompareExchange(volatile i32* dest, i32 exch,
                                               i32 comparand);
i64 TRT_STDCALL trt_InterlockedIncrement64(volatile i64* v);
i64 TRT_STDCALL trt_InterlockedDecrement64(volatile i64* v);
i64 TRT_STDCALL trt_InterlockedExchangeAdd64(volatile i64* v, i64 add);
i64 TRT_STDCALL trt_InterlockedCompareExchange64(volatile i64* dest, i64 exch,
                                                 i64 comparand);

void TRT_STDCALL trt_RtlCopyMemory(void* dst, const void* src, u64 n);
void TRT_STDCALL trt_RtlMoveMemory(void* dst, const void* src, u64 n);
void TRT_STDCALL trt_RtlZeroMemory(void* dst, u64 n);
void TRT_STDCALL trt_RtlFillMemory(void* dst, u64 n, u8 fill);
