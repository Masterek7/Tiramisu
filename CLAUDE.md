# CLAUDE.md

Guidance for AI coding agents (and humans) working in this repository.

## What this is

Tiramisu UWP: a Windows PE64 application runtime that loads PC games
in-process on Xbox Dev Mode (Wine's job, targeting UWP). Guests run natively
on x64; the runtime implements the Win32 surface on top of UWP.

- `src/trt/` — the runtime (`trt`): PE loader, module table, Win64 EH, VFS,
  and the `bridge_*.cpp` families (kernel32, d3d*, audio, steam, ...).
  Built for Linux into `tests/out/libtrt.a` by the gate, and into the UWP host.
- `src/host/` — the UWP host app (CoreWindow, swapchain, dashboard, webxfer).
  Only builds with the UWP cross toolchain (`tools/build-host.sh`).
- `src/guest/` — freestanding test guest PEs and `.def` import libraries.
- `tests/*.cpp` — offline suites linked against `libtrt.a`; `tests/py_tools/`
  — pytest suites for the Python tooling.
- `tools/` — gate, packaging, console and corpus tooling.
- `third_party/` — vendored donors (see `THIRD_PARTY_NOTICES.md`); do not edit
  unless the change is a deliberate patch of the donor.

## Commands

```sh
tools/build-test.sh                 # THE gate: libtrt.a (-Werror) + ~78 suites
SKIP_PRECOMPILE=1 tools/build-test.sh   # reuse tests/out/libtrt.a (only tests changed)
TRT_JOBS=8 tools/build-test.sh      # parallel libtrt.a compile
python3 -m pytest                   # Python tool tests (tests/py_tools)
ruff check tools tests/py_tools     # Python lint
tools/build-host.sh                 # UWP host (needs xwin + uwp-crossbuild + makemsix)
```

Toolchain selection lives in `tools/toolchain.sh` (LLVM 19 by default;
override with `LLVM_BIN`, `CLANG`, `CXX`, `LLD_LINK`, `XWIN_ROOT`). Suites write
scratch fixtures under `/tmp/tiramisu-test`. Stages that need the xwin SDK, a
local game corpus (`corpus-local/`), Celeste or `mcs` print `SKIP ...` and
continue when those are absent.

## Rules of the road

- **Fail visible, never silently.** Unimplemented paths log a named failure
  and return an honest error; never a fake success.
- **`src/trt` is `-Wall -Wextra -Werror` clean** under clang 19. Keep it so.
- **Every change lands with a test** (or a measured console boot-depth gain).
  New `src/trt/*.cpp` files are picked up by the gate's glob automatically,
  but must be added by hand to the source lists in `tools/build-host.sh`,
  `tools/corpus-run.sh` and `tools/corpus-smoke.sh`.
- **ABI ratchet:** `tests/abi-gaps.baseline` may only shrink.
- **No DRM bypass, no game files, no credentials** in the tree.
- Behaviour changes update `GAP-MAP.md` / `COMPATIBILITY.md` / `CHANGELOG.md`.
- C/C++ style: `.clang-format` (Google-based, 80 cols). Format touched lines
  only (`git clang-format`); never reformat whole files.

## Where to read more

`docs/how-it-works.md` (architecture walkthrough), `docs/status.md`,
`GAP-MAP.md` (open work), `docs/03-evidence.md` (what is proven),
`CONTRIBUTING.md`.
