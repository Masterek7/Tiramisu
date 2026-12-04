#!/usr/bin/env bash
# tiramisu/tools/toolchain.sh — one place that picks the LLVM toolchain.
# Source it (". tools/toolchain.sh"); every script that builds guests or
# libtrt.a uses the same compilers, so libtrt.a and the guest PEs come from
# one LLVM (STL/loader parity with the console build).
#
# Everything is overridable from the environment:
#   LLVM_BIN      directory holding clang/clang++/lld-link/llvm-dlltool
#                 (default /usr/lib/llvm-19/bin)
#   CLANG / CC / CXX / LLD_LINK / LLVM_DLLTOOL   individual tool overrides
#   XWIN_ROOT     xwin splat (sdk/ + crt/) for the D3D guest stages
# Already-resolved values are kept, so nested scripts inherit the parent's pick.

LLVM_BIN="${LLVM_BIN:-/usr/lib/llvm-19/bin}"
CLANG="${CLANG:-$LLVM_BIN/clang}"
[[ -x "$CLANG" ]] || CLANG="$HOME/.local/bin/clang-19"
[[ -x "$CLANG" ]] || { echo "ERROR: clang 19 not found (set LLVM_BIN or CLANG)" >&2; exit 1; }
_tc_dir="$(dirname "$CLANG")"
CC="${CC:-$_tc_dir/clang}"
CXX="${CXX:-$_tc_dir/clang++}"
[[ -x "$CC" ]] || CC="$(command -v clang)"
[[ -x "$CXX" ]] || CXX="$(command -v clang++)"
if [[ -z "${LLD_LINK:-}" ]]; then
  for _tc_c in "$LLVM_BIN/lld-link" "$HOME/.local/bin/lld-link" "$(command -v lld-link || true)"; do
    [[ -n "$_tc_c" && -x "$_tc_c" ]] && { LLD_LINK="$_tc_c"; break; }
  done
fi
[[ -n "${LLD_LINK:-}" && -x "$LLD_LINK" ]] || { echo "ERROR: lld-link not found (set LLD_LINK)" >&2; exit 1; }
LLVM_DLLTOOL="${LLVM_DLLTOOL:-$LLVM_BIN/llvm-dlltool}"
XWIN_ROOT="${XWIN_ROOT:-$HOME/.cache/uwp-crossbuild/xwin}"
export LLVM_BIN CLANG CC CXX LLD_LINK LLVM_DLLTOOL XWIN_ROOT
unset _tc_dir _tc_c
