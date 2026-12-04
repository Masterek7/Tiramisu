<!-- Moved out of README.md to keep the landing page short. -->

# Status

> Every layer is "done" only when a test or a console run proves it.
> Failures are **visible and named** — never silent.

| Layer | State |
|---|---|
| Offline loader (real PE guest executed on Linux) | **PASS** — mapping, DIR64/HIGHLOW reloc, import binding, delay imports, W^X seal, entry execution |
| Win64 C++ EH (SEH) | **PASS** — pass-1 personality search, RtlUnwindEx pass-2, funclet rethrow splice, geometric purge, VEH, boundary swallow pad |
| Real-game corpus | **PASS** — 29 PEs load; RACCOIN playable and God of War rendering on console; UltraPool/GoNext/OrTMM boot |
| Import coverage | **PASS** — corpus bind simulation: 100% real, 0 unresolved, 0 named-silent, 0 recorded; empty gap worklist |
| ABI conformance ratchet | **PASS** — every claimed BUILTIN answers the dispatcher's argument count; baseline may only shrink (suite 50) |
| D3D11/DXGI guest | **PASS on console** — real device + CoreWindow swapchain used by both titles |
| D3D12 | **BUILT** — console forwards to real `d3d12.dll`; offline software runtime at MSVC vtable offsets; real root-signature serialization (suite 54) |
| D3D9/D3D8/DDraw → D3D11 bridges | **BUILT** — SDK-exact vtables |
| Vulkan 1.0–1.3 ICD (SPIR-V→HLSL→D3D11) | **BUILT** — Godot 4.3 boots through it; bounded on-disk SPIR-V cache |
| Audio (XAudio2 / DirectSound / WASAPI / OpenAL / winmm / **FMOD**) | **BUILT** — one real XAudio2 2.8 sink; FMOD WAV/OGG decode for real |
| winmm devices (waveOut / waveIn / MIDI synth / timers) | **BUILT** — one real playback device, one real capture device, a virtual MIDI synthesizer, real `timeSetEvent` threads (suites 51, 53, 57, 58) |
| msacm32 codecs | **BUILT** — IMA/MS ADPCM and u-law/A-law decode + PCM conversion, pinned to hand-computed vectors (suite 52) |
| Memory + budget governor | **BUILT** — 5 GB commit ledger; read-only file views **mapped, not copied** (VA-only, SSD↔RAM overlap); W^X two-phase JIT (mono enabler), write-watch |
| Guest-shipped DLLs, delay imports, api-set contracts | **BUILT** — recursive bind, DllMain run, UCRT C-library real answers |
| Ordinal imports | **FIXED** — ordinals classify as the `#<n>` export they bind; oleaut32 ordinals map to real conversions |
| Dynamic API synthesizer | **BUILT** — unknown symbols get fail-visible thunks with deduced ABI and plausible returns |
| Registry, COM/OLEAUT, shell, COMCTL, GDI, **GDI+** | **BUILT** |
| Media Foundation (`mfplat`) | **BUILT** — real media type / memory buffer / sample objects (suite 55) |
| Steam | **BUILT** — QR sign-in to your account, WebAPI library/friends, CM WebSocket + CDN depot download; **no DRM bypass** |
| ISO / disc images | **BUILT** — `.iso` → read-only `D:` drive, lazy per-file extraction |
| Settings + linkage | **BUILT** — 30 keys, per-title profile, all bridge hooks proven connected (suite 34b) |
| Crash bundles + watchdog | **BUILT** — bounded one-file post-mortems, 1 Hz memory-ledger trail, last-resort guest-thread kill |
| Input (keyboard/mouse/gamepad, DInput8, XInput, Raw Input) | **PASS (RACCOIN)** — CoreWindow events → guest getters + pump; pad-as-mouse |
| Console run | **PASS (2026-11-21)** — RACCOIN playable; God of War renders the forest; **Celeste playable (title, menu, Chapter 1)** |
| ARM64 or other non-x86 guests | **not supported** — see GAP-MAP; PE32 (x86-32) is staged via the x86-32 JIT |

<details>
<summary><b>Full layer-by-layer table (70+ rows)</b> — click to expand</summary>

| Layer | State |
|---|---|
| UWP host (CoreWindow/D3D11/XInput/LocalState log) | **BUILDS** — signed `Tiramisu.msix` produced and verified |
| Phone transfer (QR on TV → upload zip → launch) | **BUILT** — ws2_32 HTTP server, miniz zip extraction, launch handoff; console verdict pending |
| DirectInput 8 | **BUILT** — SDK-exact vtables, mouse deltas + 256-key map from the real input ring |
| Real file enumeration (FindFirstFile family) | **BUILT** — dual-platform REAL (Linux readdir / console native passthrough), SDK-exact 592-byte `WIN32_FIND_DATAW` |
| Temp-path boot chain (PyInstaller) | **BUILT** — `GetTempPathW/2W`, VFS-relative resolution |
| /GS cookie killer | **FIXED** — `GetFileAttributesExW` layout bug found by hardware watchpoint; regression test in `test_engine.cpp` STAGE 9 |
| shlwapi / shell32 / shfolder | **BUILT** — Path* helpers, SHGetFolderPath W/A, KnownFolders, real IMalloc |
| COM boot + OLEAUT | **BUILT** — CoInitialize (STA/MTA nesting), CLSID personalities with GUID-named failures, BSTR, SafeArrays, Variants |
| COMCTL32 + GDI32 + GDIPLUS | **BUILT** — InitCommonControlsEx + ordinal `#380`, subclass family, GDI object table, GDI+ flat API (launcher UI, recorded draws) |
| UCRT C-library surface | **BUILT** — 115 ms_abi host-libc wrappers (heap/str/wcs/math/qsort/_initterm) — MinGW guests survive DllMain |
| Boot determinism — UNCERTAIN-7 all BUILTIN | **BUILT** — wininet/psapi/iphlpapi/imm32/crypt32/dbghelp honest-runtime bridges; MiniDumpWriteDump writes a REAL text crash report through the VFS |
| D3DX9 / D3DX10/11 | **BUILT** — exact math, texture load (BMP/TGA/PNG/DDS), ID3DXSprite quad batching |
| Image parsers + stb_image | **BUILT** — hand PNG/DDS decoders + vendored stb_image fallback |
| GLSL/SPIR-V → HLSL | **VENDORED** — mojoshader, d3d8to9, gl4es, stb_vorbis (licenses kept) |
| msacm32/msvfw32/winspool | **BUILT** — ACM decodes ADPCM/u-law/A-law; no-printer answers stay honest |
| Pre-boot compat scanner | **BUILT** — shelf reads each PE and flags steam-auth/d3d9/d3dx9/dsound/ddraw/d3d11 before launch |
| Engine synthesizer | **BUILT** — evidence-based engine classification from import + delay-import tables, profile synthesis |
| Launcher setup UI | **BUILT** — first-run live checklist; A opens the shelf |
| Steam tab + library | **BUILT** — QR, account, owned games, friends, depot download progress |
| Async file I/O + mmap | **BUILT** — overlapped reads → GQCS packets, `TRT_IO_MMAP_MIN` mmap fast path, suite 42 |
| Budget governor | **BUILT** — one 5 GB ledger; over-budget refusals named; suite 41 |
| File-backed views (SSD↔RAM overlap) | **BUILT** — read-only `MapViewOfFile` maps the page cache instead of copying; VA-only charge, async readahead, write/COW + past-EOF + `TRT_MAP_MODE=copy` keep the copy path; suite 41b |
| Texture quality policy | **BUILT** — anisotropy tiers that only lower a guest's own request |
| SPIR-V shader cache | **BUILT** — bounded on-disk cache round-tripping bindings + push constants |
| Crash bundles | **BUILT** — fault, registers, stack, settings, shader census, log tail; bounded directory |
| Watchdog | **BUILT** — 1 Hz memory/ledger trail, last-resort kill |
| ABI gap baseline | **BUILT** — `tests/abi-gaps.baseline`, may only shrink |

</details>
