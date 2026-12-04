<!-- Moved out of README.md to keep the landing page short. -->

# How it works

The stack answers nine separate questions, in the order a game asks them:
**load it, bind it, run it, fit it in memory, draw it, make it audible,
connect it, survive in it, and prove it.** Each section below is one of those.

### 1. Load — the PE64 loader

A real Windows PE64 is mapped from the game directory (or a mounted `.iso`):
DOS → NT headers → section mapping with per-section protections → DIR64 /
HIGHLOW relocations → import binding → TLS callbacks → **delay imports bound
eagerly** (resolvable symbols get real addresses; unresolvable ones get a
fail-visible thunk so the game boots and the log names the gap) → the whole
image is **W^X sealed** (code pages RX, no RWX ever — a two-phase JIT
fallback arms RW and flips RX on `FlushInstructionCache` for engines that
JIT, like Unity mono).

Before any of that, two scanners decide *what* is about to be loaded:

- **The pre-boot compat scanner** reads each shelf entry's PE machine type and
  full import table (RVA→file-offset through the section table) and flags
  `[steam-auth]`, `[d3d9 OK]`, `[d3d11 OK]`, 32-bit, managed — so a title that
  cannot start is labelled before it is launched instead of after it fails.
- **The engine synthesizer** classifies a transferred or local game folder by
  evidence: it parses the chosen executable's real import *and delay-import*
  tables, so a title is called Unity only when it actually imports
  `UnityPlayer.dll`/`mono`, FNA when it imports `FNA.dll`, D3D9 when it imports
  `d3d9.dll`, and so on (file names are a secondary signal, used only where an
  engine is loaded by name at runtime). It then synthesizes the graphics,
  audio, Steam sandbox and launch profile the title needs.

### 2. Bind — the module table

Every import routes to one of three classes:

- `SYSTEM` — the console's real DLL (proven-present families only; the host
  binds via `LoadLibraryW`+`GetProcAddress`),
- `BUILTIN` — Tiramisu implements it with Wine-observable semantics
  (kernel32 core/memory/thread, user32 window layer, graphics, audio, COM,
  registry, `mfplat`, `d3d12`, ~25 families, ~2,000 functions),
- `STUB` — exported, logs when called, returns 0: **fail-visible, never a
  silent lie**.

Guest-shipped DLLs (UnityPlayer, GameAssembly, SDL3, libstdc++, FMOD, Oodle,
Bink, DirectStorage…) load recursively as real PEs and their
`DllMain(PROCESS_ATTACH)` actually executes. Third-party middleware that only
needs to exist (`oo2core_*.dll`, `bink*64.dll`, `dstorage*.dll`) is claimed and
answered honestly, so the title takes its fallback path (standard
decompression, skipped video, standard I/O) instead of failing at load.

Three mechanisms keep binding from lying about itself:

- **Ordinal imports bind and are classified by their real identity.** An
  ordinal has no name, and the classifier used to fall through to
  `UNRESOLVED` even though the bind had succeeded (85 ordinals across the
  corpus: 45 oleaut32, 38 wsock32, 2 xinput1_3). Ordinals now classify as the
  `#<n>` export they bound, and the ordinals the corpus actually uses map to
  real semantics (oleaut32 conversions instead of a zero-filling
  `VariantInit` stand-in).
- **The dynamic API synthesizer** covers the unknown: a symbol or module that
  is not in any catalog gets a synthesized, fail-visible thunk with a deduced
  calling convention and a plausible return (a valid pseudo-handle, `TRUE`,
  `S_OK`, a version number) instead of `TRT_ERR_IMPORT` at load. A game loads
  and logs the gap rather than refusing to start.
- **The ABI conformance ratchet** is the guard rail. Tiramisu's worst failure
  mode is not a missing function — it is a *registered* function whose calling
  convention the x86 dispatcher must guess; a 1-argument stdcall guessed as
  4-argument pops 12 extra bytes and returns into garbage (OpenTTD jumped to
  `0x0000B5E3` exactly that way). Suite 50 enumerates the whole registry,
  requires an ABI answer for every symbol Tiramisu claims, and compares the
  remaining gaps against `tests/abi-gaps.baseline`: the list may shrink, never
  grow.

### 3. Run — native execution

The guest's entry point is called on a host thread at native speed. `trt`
provides Win32 thread semantics, sync primitives, TLS, real file enumeration,
async file I/O with completion ports, and the memory governor. Everything a
title can tune is read once per process and pushed into the bridges through
`extern "C"` hooks — and those hooks are now *proven* to be connected: they
used to be weak symbols whose getters lived in a C++ namespace, so six
documented knobs (OS personality, write-watch, pad vibration, input deadzone,
memory budget, audio buffer) silently reported their built-in defaults
whatever the user set. Suite 34b declares the hooks strongly and fails the
link if `settings.cpp` stops exporting or forwarding any of them.

Settings live in `LocalState\settings.ini` and in a per-title
`tiramisu.profile.ini` (the only channel a packaged app can read for a single
game). The dashboard and the phone web UI edit the same store over
`GET/POST /api/settings`:

| Key | What it controls |
|---|---|
| `default_input`, `mouse_speed`, `wheel_speed`, `input_deadzone`, `pad_vibration` | input mode (`auto`/`controller`/`kbm`/`pad2kbm`), pointer feel, pad rumble |
| `os_major`, `os_minor`, `os_build` | the Windows version reported to games (Win11 personality) |
| `write_watch` | `GetWriteWatch` kill-switch |
| `memory_budget_mb`, `fsb_decode`, `audio_buffer_ms` | the 5 GB ledger, console FSB5 decode, audio latency |
| `frame_rate_cap`, `vsync`, `resolution_scale`, `texture_quality` | presentation pacing, render scale, anisotropy tier (§5) |
| `shader_cache`, `log_lines`, `crash_report`, `steam_auth` | SPIR-V cache, log ring size, crash bundles (§8), Steam sign-in |

### 4. Fit — the 5 GB ledger and the SSD↔RAM overlap

A packaged UWP app on Xbox gets **5 GB of commit**. Games do not politely stay
under it: a Unity title maps its `StreamingAssets` bundle, an Unreal title maps
`.pak`, and most engines call `CreateFileMapping` + `MapViewOfFile` on a rolling
window over a multi-GB archive to read whatever the next level needs. Copying
each window into private memory charges that window against the same 5 GB the
game needs for textures, meshes and heaps — so the archive competes with the
game for the budget, and the game loses.

Tiramisu answers the two questions the guest actually asks separately:

| Question the guest asks | API | What it costs |
|---|---|---|
| "How much may I **commit**?" | `VirtualAlloc`, heap, anonymous mappings | the 5 GB ledger, byte for byte |
| "How much may I **address**?" | read-only `MapViewOfFile` over a real file | address space only (`TRT_MEM_VA_BUDGET_MB`, 64 GB default) |

A read-only view over a real file is **mapped, not copied**:
`mmap(PROT_READ, MAP_PRIVATE, fd, page_aligned_offset)`. The view's pages *are*
the file's clean page cache — the bytes the SSD already delivered — so:

- the window costs **address space, not commit**. A 4 GB archive streams through
  the ledger instead of being copied into it, and the game keeps the 5 GB for its
  own allocations;
- the pages are **shared** with every other reader of the same file and are
  **reclaimable for free**. Under pressure the kernel drops them and the next
  touch re-faults them from the SSD — a slower frame beat instead of a refused
  allocation (`OutOfMemory` / a failed `MapViewOfFile`) that ends the session;
- `madvise(MADV_WILLNEED)` starts the SSD→page-cache read **asynchronously**
  when the view is created, so the first touch usually hits resident pages
  (`TRT_MAP_READAHEAD=0` turns the hint off);
- nothing is written back: a read-only view has no divergent state to lose, and
  the archive stays byte-identical — the suite reads the file back after the
  views are gone and compares it byte for byte.

The copy path stays, because three cases cannot be mapped:

- **write, `FILE_MAP_COPY` and `FILE_MAP_EXECUTE` views** — a copy-on-write
  view is writable through its own private pages (mapping it read-only would
  fault the guest's first store), a write view must never land in the archive,
  and an execute view needs executable protection. Write views are flushed back
  on `FlushViewOfFile` / `UnmapViewOfFile` exactly as Windows guarantees; COW
  pages are discarded with the view, as Windows does;
- **views that reach past EOF** — a mapped page beyond the end of the file would
  fault with `SIGBUS` on touch, so the window is copied and **zero-filled** to
  the requested length;
- **non-regular files and non-Linux hosts** (the console build) — there is no
  host descriptor to map, so the private-buffer path runs unchanged. A build
  that cannot map behaves exactly as it did before.

Per-view bookkeeping keeps the ledger exact. Every view records what it actually
charged (`charge_span`, VA-only for file views, the full window for copy views)
and what it owns (`munmap` base + span, or a heap block), so `UnmapViewOfFile`
and LRU eviction discharge exactly that and release exactly that: a file view is
never `free()`d, a copy view is never `munmap`ed. The governor's one-line report
separates the two pools:

```text
memory budget: 1834/5120 MB committed (612 MB mapped views,
               2880 MB file-backed page cache, peak 2049 MB, 0 refusals;
               VA 4210/65536 MB reserved, peak 4822 MB, 0 refusals)
```

Everything is read once per process, so a title can be diagnosed without a
rebuild:

| Variable | Default | Meaning |
|---|---|---|
| `TRT_MAP_MODE` | `file` | `copy` restores the private-copy path for **every** view (diagnosis / A-B a title) |
| `TRT_MAP_READAHEAD` | on | `0` disables the `MADV_WILLNEED` SSD prefetch hint |
| `TRT_MEM_BUDGET_MB` | `5120` | commit ledger size — the console's Game-package limit |
| `TRT_MEM_VA_BUDGET_MB` | `65536` | address-space budget for mapped views |
| `TRT_IO_MMAP_MIN` | `1048576` | reads at or above this size take the mmap fast path |

The first read-only view logs the active strategy, so a console log always says
which one a title got:

```text
trt: mem: read-only map mode = file — views are file-backed page cache
     (mapped, not copied; clean pages reclaimable, re-faulted from the SSD;
      TRT_MAP_MODE=copy restores the copy path)
```

What this changes in practice: an archive window that used to consume commit
now consumes VA, so titles whose data files are bigger than the budget can
stream them; the pages the game is actually using stay hot in the page cache
while the ones it has moved past are free to drop; and the failure mode for a
too-large working set becomes a slower read from the SSD rather than a refused
allocation. Offline proof is suite 41b (`tests/test_mem_mapfile.cpp`): bytes
served from the archive, no commit charged, VA charged, misaligned offsets,
write and copy-on-write views staying on the copy path (a COW view takes a
real guest write), cross-EOF zero-fill, the archive left byte-identical, and
both ledgers returning to baseline — plus a re-exec probe that proves
`TRT_MAP_MODE=copy` restores the old accounting.

### 5. Draw — the console passthrough

The guest's `D3D11CreateDevice` gets the **host's real console device**;
`CreateSwapChainForHwnd` (and every other swapchain-creation variant) gets a
proxy over the **host's real CoreWindow swapchain** — `Present`,
`GetBuffer`, `ResizeBuffers` forward to real console DXGI. D3D9/D3D8/DDraw
games are translated onto the same backend. Vulkan games run through the
built-in Vulkan 1.0–1.3 ICD: SPIR-V → HLSL → D3D11 on the console GPU.
OpenGL games ride the gl4es-derived GL→D3D11 path. Shader execution is
**the console's real D3D11** — no shader translation needed for D3D11 guests.

D3D12 has two implementations behind one interface, because it has two jobs:

- **on console** it forwards to the real hardware `d3d12.dll` and integrates
  with the DXGI CoreWindow swapchain in the D3D11/DXGI bridge — the console
  has a real D3D12 driver, so the guest's device, queues and fences are real;
- **offline, on Linux** it is a full stateful software COM runtime —
  `ID3D12Device4`, command queue, graphics command list, fence, resource,
  descriptor heap, root signature and pipeline state — laid out at the exact
  MSVC Win64 vtable offsets, so a title's command recording path executes and
  its draws are recorded and named (that is what `recorded` means in the
  support matrix; it is honest about being a recording, not a render).

Root signatures are real in both: `D3D12SerializeRootSignature` and
`D3D12SerializeVersionedRootSignature` carry the actual layout (not `S_OK`
with an empty container), both deserializers hand the layout back, and
`CreateRootSignature` sees it — suite 54. `texture_quality` is a real lever
too, not a stored number: the tier caps anisotropic filtering at 1× / 4× /
16× / 16× and **never raises** a guest's request, so a lower tier spends less
bandwidth on angled surfaces and a higher tier can never exceed what the title
asked for.

Vulkan's SPIR-V → HLSL results are cached on disk (`shader_cache`): the codec
round-trips every field a caller reads — the text *and* the bindings and push
constants the pipeline builder consumes — rejects anything malformed, and keeps
the directory bounded. A cold start compiles once; a warm start reads a file.

### 6. Hear — one mixer, real devices, real codecs

Every audio API a game ships with lands on **one real XAudio2 2.8 mixer**
(48 kHz stereo master voice) fed by a per-format source-voice ring: XAudio2,
DirectSound, WASAPI, OpenAL, `winmm` and FMOD all submit into it, and the
console's real audio hardware plays it.

The `winmm` surface — which engines use as the *cheap* audio path and as the
frame clock — is no longer a set of zero answers:

- **`waveOut` is one real device**: enumerable, readable `WAVEOUTCAPS`,
  PCM-only open (everything else rejected rather than silently mangled), and a
  written `WAVEHDR` comes back marked done instead of sitting in the queue
  forever. A title that sees `waveOutGetNumDevs() == 0` disables audio
  entirely; it now sees one.
- **`waveIn` is one real capture device** with the real `WAVEHDR` contract:
  device enumeration, caps, PCM-only open, and an added buffer comes back
  completed with recorded bytes. Zero devices makes an engine disable voice
  capture outright.
- **MIDI has a virtual synthesizer device**: `midiOutGetNumDevs` reports one,
  `DevCapsW/A` describe it, open/close works, short and long messages dispatch,
  volume is readable and settable, and headers prepare and unprepare.
- **Multimedia timers are real**: `timeSetEvent` starts a thread that sleeps to
  its deadline and fires — `TIME_ONESHOT` exactly once, `TIME_PERIODIC`
  repeatedly — and `timeKillEvent` joins that thread and stops the firing
  (unknown id: `TIMERR_NOCANDO`).

`msacm32` used to answer `ACMERR_NOTPOSSIBLE` for every non-PCM request, which
made engines fall back to uncompressed audio (or to nothing). The codec engine
now **decodes** IMA and MS ADPCM and u-law/A-law and performs PCM format
conversion, driven through the real `ACMSTREAMHEADER` contract
(open → prepare → convert → close). Its output is pinned against
hand-computed vectors, not against itself (suites 51–53, 57–58).

FMOD gets its own bridge (WAV/OGG decode for real); FSB5 sample decode stays
off on console behind `fsb_decode` because it heap-corrupted on the Series S,
with envelope sanity checks (`trt_fsb5_header_sane` / `trt_fsb5_sample_sane`)
so a malformed bank fails named instead of reading out of bounds.

### 7. Connect — Steam, Media Foundation, COM

**Steam** is the one place where "your own account" is the whole rule. The
guest's `steam_api64.dll` surface (277 imports in the corpus, all real)
answers honestly, and the host carries a native Steam client:

- **QR sign-in** to *your* account (`BeginAuthSessionViaQR` →
  `PollAuthSessionStatus`), with persisted credentials and the identity pushed
  into `trt_steam_identity` so the guest's `SteamAPI_GetSteamID` agrees with
  who actually signed in;
- **WebAPI**: account profile, owned games (`GetOwnedGames`) and friends feed
  the dashboard's Steam tab and the shelf's library;
- **CM WebSocket + protobuf** with BCrypt AES-256/SHA-1, and a **CDN depot
  downloader** (VDF `appinfo` parse → depot/manifest → VZ chunks → LZMA1 →
  files into the games directory), so a title you own can be fetched on the
  console itself;
- **the lifecycle the API expects**: `SteamAPI_Init`/`Shutdown`,
  `RunCallbacks`, callback and call-result registration/unregistration, plus
  `SteamApps`/`SteamClient`/`SteamFriends`/`SteamUser`/`SteamUtils` and the
  `ISteamFriends`/`ISteamUserStats`/`ISteamMatchmaking`/`ISteamNetworking`
  accessors — every one of them driven through its real vtable in suite 55.

What it will not do: bypass DRM. There is no license forging, no decryption of
someone else's content, no Xbox security bypass. An ownership question is
answered from your own account's library, and where it cannot be answered it
says so.

**Media Foundation** (`mfplat.dll`) was claimed and named-silent; it now backs
real objects — `MFStartup`, `MFCreateMediaType`, `MFCreateMemoryBuffer`,
`MFCreateSample` — with working COM vtables, so a video path can set a type,
fill a buffer, wrap a sample and read its values back instead of getting an
empty object that answers `S_OK` and nothing else.

**COM/OLEAUT** gets the same treatment: `CoInitialize` (STA/MTA nesting),
CLSID personalities with GUID-named failures, `BSTR`, `SafeArray`, `Variant`,
and the ordinal mapping fixes above.

### 8. Survive — exceptions, crash bundles, watchdog

Full Win64 C++ EH — the part that took the longest: `.pdata` personality
search, two-pass `RtlUnwindEx`, MSVC funclet rethrow splicing, VEH
first-chance, and the host→guest boundary pad for exceptions that escape the
guest. Measured on real Unity IL2CPP games whose engines raise managed
exceptions through native frames.

On a console there is no debugger and no way to attach one, so failure has to
leave a body:

- **Crash bundles.** A fatal fault writes one text file into
  `LocalState\crash` containing every fact a post-mortem needs — the fault,
  registers, stack, the settings in force, the shader census and the log tail.
  Empty sections say so instead of vanishing, and the directory is bounded
  (`crash_report_trim`) so a crash loop cannot fill the console disk. It is
  opt-in through `crash_report`; the toggle existed long before anything
  behind it did.
- **A 1 Hz watchdog.** The host logs total app memory and the guest ledger
  trajectory every second, so the last lines before a death show the slope
  rather than a cliff, and a guest thread that ignores every polite signal is
  force-killed as a last resort after the log has named it.
- **Lifecycle.** Where the host exposes it, `CoreApplication` suspend/resume
  is hooked; where it does not, the log says so instead of pretending.

### 9. Prove — measured, not promised

Every claim in the status table traces to a test or a captured log — see
[docs/03-evidence.md](03-evidence.md). `tools/build-test.sh` is the
offline gate: 78 stages that build the runtime, link real PE guests against
it and execute them, on Linux, with no console and no network. Two of them
are worth calling out because they define the shape of every other claim:

- **The mock-render gate.** With mock GPU hooks injected, a real game's
  **render loop executes end-to-end** and every vtbl call is counted:

  ```text
  RACCOIN.exe (real Unity IL2CPP Steam game) — offline boot ladder:
    CRT-STARTUP → WINMAIN → UNITYMAIN2 (IAT-probed) → WINDOW →
    D3D11 DEVICE ACQUIRED → PUMP ENTERED → PUMP QUIT
    mock-render gate: 2,730,468 device-context calls, ~268,000 DrawIndexed
    in the 10 s window, clean ExitProcess(0).                     7/7 markers
  ```

- **The corpus coverage self-test.** The corpus is bind-simulated PE by PE
  and every import classified `real` / `recorded` / `named-silent` /
  `unresolved`. The current matrix is 100% real with **zero unresolved** and
  zero named-silent across the whole corpus; `docs/gap-worklist.md` (generated
  from the same run) is empty, which is the point — a non-empty worklist is a
  measurement of what is missing, not a wish list.
