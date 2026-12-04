<div align="center">

<img src="docs/banner-chrome.png" alt="Tiramisu UWP — PC games on Xbox Series X|S" width="100%"/>

# Tiramisu UWP

### Run PC games on Xbox Series X|S & Xbox One / One S / One X — natively.

**A Windows PE64 application runtime for Xbox Dev Mode.**
Wine's job, targeting UWP instead of POSIX.

[![Cuphead playable](https://img.shields.io/badge/Cuphead-playable-brightgreen)](#cuphead--native-xbox-gameplay)
[![Celeste playable](https://img.shields.io/badge/Celeste-playable-brightgreen)](#celeste--playable)
[![RACCOIN playable](https://img.shields.io/badge/RACCOIN-playable-brightgreen)](#raccoin--playable)
[![God of War renders](https://img.shields.io/badge/God%20of%20War-renders-blue)](#god-of-war--boots-and-renders-the-forest)
![Suites](https://img.shields.io/badge/offline%20suites-78-blue)
![Coverage](https://img.shields.io/badge/corpus%20imports-100%25%20real-brightgreen)
![Platform](https://img.shields.io/badge/platform-Xbox%20One%20%7C%20One%20S%20%7C%20One%20X%20%7C%20Series%20X%7CS-107C10?logo=xbox&logoColor=white)
![License](https://img.shields.io/badge/license-MIT-green)
![DRM](https://img.shields.io/badge/DRM%20bypass-none%2C%20ever-red)

[Install](#-quick-start-xbox-dev-mode) · [What Works](#-before-you-download-what-works-today) · [Console proof](#console-proof) · [What boots](#-what-boots-today) · [Build](#-build-from-source-linux) · [Issues](https://github.com/xanstomper/Tiramisu/issues/new/choose)

**[⬇ Download Latest Release](https://github.com/xanstomper/Tiramisu/releases)** · **[🎮 Compatibility Matrix](docs/title-matrix.md)** · **[📋 Supported Games](docs/SUPPORTED_GAMES.md)** · **[▶ Cuphead Gameplay](#cuphead--native-xbox-gameplay)**

</div>

> [!NOTE]
> **This is a fork** of [xanstomper/Tiramisu](https://github.com/xanstomper/Tiramisu).
> Signed releases, issues and discussions live upstream, so the download,
> issue and discussion links below point there on purpose. Source changes in
> this fork are on [Masterek7/Tiramisu](https://github.com/Masterek7/Tiramisu).

> [!IMPORTANT]
> **Before you download — what works today:**
> - **x64 (`PE32+`) Windows games are the supported target. PE32 (`x86-32`) is experimental via the in-tree JIT.** ARM64 guests, kernel anti-cheat (EasyAntiCheat/BattlEye), Xbox GDK/GameOS packages (for example a `MicrosoftGame.Config` + `gameos.xvd` console build), and heavy desktop productivity suites (After Effects, DaVinci Resolve) are **not** supported.
> - **APIs today:** D3D11, D3D9/D3D8, Vulkan (via SPIR-V→HLSL→D3D11), and OpenGL. **D3D12 execution, Bink video cutscenes, and Wwise audio** are still incomplete/experimental.
> - **Celeste v1.4.0.0 is playable but silent.** FSB5 Vorbis decode is disabled on console after it heap-corrupted on a Series S; `fsb_decode=1` is test-only. See [known issues](docs/known-issues.md).
> - **Xbox One family profiling (offline-tested):** Native CPUID/RAM detection and host profile defaults cover Original Xbox One (Durango), Xbox One S (Edmonton), and Xbox One X (Scorpio). The 32 MB ESRAM path is budget accounting only, and none of this has been verified on One-family hardware yet. See [docs/xbox-one-family.md](docs/xbox-one-family.md).
> - **Set Dev Home to Game mode (5 GB RAM)** and **back up your saves** via the LAN dashboard (`Saves & Support → Backup Saves (.zip)`) before uninstalling or updating Tiramisu — Xbox Dev Mode wipes `LocalState` on uninstall.

---

## What is this?

One signed UWP app that loads Windows `.exe`s **in-process** on Xbox
Series X|S Dev Mode. No CPU emulation for 64-bit games: the console is x64,
so guests run at **native speed** on the same core, the same ABI, the same
process — Tiramisu is the operating system around them.

```text
Tiramisu UWP host (CoreWindow + D3D11 flip + XInput/GameInput, 5 GB as a Game package)
  └── trt — Tiramisu runtime
        ├── PE64 loader      map → sections → relocate → bind imports → TLS → delay imports
        ├── Win64 EH         .pdata personality, RtlUnwindEx, funclets, VEH
        ├── module table     every import routed: SYSTEM | BUILTIN | STUB
        ├── ABI ratchet      every claimed symbol answers the dispatcher's argument count
        ├── bridges          Win32 families implemented on UWP
        │   ├── graphics     D3D11/DXGI (real device passthrough), D3D12 (real on console,
        │   │                software runtime offline, root-signature serialization),
        │   │                D3D9/8/DDraw→D3D11, D3DX9/10/11, OpenGL→D3D11 (gl4es-derived),
        │   │                Vulkan 1.0–1.3 ICD (SPIR-V→HLSL→D3D11, on-disk shader cache),
        │   │                GDI32, GDI+ (launcher UI)
        │   ├── audio        XAudio2 / DirectSound / WASAPI / OpenAL / winmm waveOut+waveIn /
        │   │                MIDI synth / FMOD → one real XAudio2 2.8 mixer;
        │   │                msacm32 decodes ADPCM and u-law/A-law instead of refusing
        │   ├── system       kernel32 core+mem+thread, ntdll, advapi32 registry, ole32/oleaut,
        │   │                mfplat, shell32/shlwapi, comctl32, crypt32, bcrypt, wininet,
        │   │                psapi, iphlpapi, imm32, dbghelp, setupapi/HID, winrt (Gamepad…)
        │   └── steam        QR sign-in to YOUR account, WebAPI library/friends,
        │                    CM WebSocket + CDN depot download — no DRM bypass, ever
        ├── VFS              C:\ → LocalState\drive_c, D:\ → mounted .iso, Z:\ → package
        ├── budget governor  one 5 GB ledger for VirtualAlloc commit + heap + mapped views;
        │                    read-only file views charge ADDRESS SPACE only (SSD↔RAM overlap)
        ├── async I/O        overlapped reads → GQCS packets, mmap fast path (TRT_IO_MMAP_MIN)
        └── forensics        crash bundles (fault, registers, stack, settings, log tail) +
                             a 1 Hz watchdog that names a wedged guest before killing it
```

Two ideas carry the whole design:

- **Fail visible, never silently.** Every unimplemented import binds to a
  thunk that logs itself and names the gap; every over-budget allocation is
  refused with a name; every stub hit in a log is roadmap work. A game that
  cannot do something should say so, not corrupt itself quietly.
- **The console already has the hardware.** D3D11, D3D12, XAudio2 and the CPU
  are real. Tiramisu translates API *semantics*, not instructions.

## Console proof

These captures show the signed Tiramisu MSIX executing Windows game code on
an Xbox Series S in Dev Mode.

### Cuphead — native Xbox gameplay

The original Windows x64 build runs natively on Xbox Series S in Dev Mode
through Tiramisu 0.2.5.12. Its main menu and the opening section of Forest
Follies rendered at 1280 × 720. The clip shows Cuphead running, jumping, and
shooting during encounters with enemies.

![Cuphead running, jumping, and shooting in Forest Follies on Xbox Series S](docs/proof/cuphead-gameplay.webp)

</details>

![Cuphead main menu on Xbox Series S](docs/proof/cuphead-main-menu.jpg)

The silent 17-second MP4 uses 43 Xbox Device Portal captures at about 2.4 frames per second. During the take, the median game presentation rate was 47.9 D3D11 Presents per second. [Runtime evidence](docs/proof/xbox-series-s-2026-11-28-cuphead-720p-02512.json)

### RACCOIN — playable

RACCOIN is a Unity 6 IL2CPP build using D3D11. It reaches its own menu and
plays a run.

<table>
<tr>
<td width="50%"><img src="docs/proof/raccoin-main-menu.png" width="100%" alt="RACCOIN main menu on Xbox"/><br/>
<sub><b>Main menu.</b> Play Game, Collection, Profile, Quit. Version 1.0.15.</sub></td>
<td width="50%"><img src="docs/proof/raccoin-gameplay.png" width="100%" alt="RACCOIN gameplay on Xbox"/><br/>
<sub><b>Run in progress.</b> Round 8/15, Current 392, Combo 35, a full coin bed.</sub></td>
</tr>
</table>

[![RACCOIN gameplay, 7.2 s capture](docs/proof/raccoin-gameplay.gif)](docs/proof/raccoin-gameplay.mp4)

Over the clip the HUD goes from Current 116 to 392, Top 1 from 22 to 61, Hand
In from 44 to 19, and Score Rate from 1.0 to 2.8, while the coin bed keeps
moving. The last frame matches the gameplay still, so both come from the same
run. The clip is 36 frames captured at 5 fps; that is the capture rate, not
the game's frame rate.

### Celeste — playable

**Celeste v1.4.0.0** (XNA/Mono, FNA stack) is playable on the Series S — the
first **managed .NET game** to run on Tiramisu. The 32-bit engine embeds a
UWP build of Mono 6.8.0.105 and drives FNA3D against the host's real D3D11
device + CoreWindow swapchain.

<table>
<tr>
<td width="50%"><img src="docs/proof/celeste-title.jpg" width="100%" alt="Celeste title screen on Xbox"/><br/>
<sub><b>Title screen.</b> Mountain logo, icy letters, snow particles. v1.4.0.0.</sub></td>
<td width="50%"><img src="docs/proof/celeste-menu.jpg" width="100%" alt="Celeste main menu on Xbox"/><br/>
<sub><b>Main menu.</b> Climb, Options, Credits, Exit — fully navigable.</sub></td>
</tr>
</table>

[![Celeste first gameplay test, in greyscale](docs/proof/celeste-greyscale-test.gif)](docs/proof/celeste-greyscale-test.mp4)

**The greyscale bug.** The first gameplay test rendered in full greyscale:
the PNG decoder computed the wrong bytes-per-pixel for RGB images (2 instead
of 3), scrambling the color-grading lookup tables Celeste loads as PNGs — so
the (correct) scene graded to grey and Madeline's red hair showed green.
Console tests plus a GPU LUT readback pinned it, and a one-line patch fixed
it ([`e776951`](https://github.com/xanstomper/Tiramisu/commit/e7769512dadd0d71f0dede486e283dfb49046f0f)).

[![Celeste Chapter 1 gameplay, in color](docs/proof/celeste-gameplay.gif)](docs/proof/celeste-gameplay.mp4)

**Chapter 1: Forsaken City, in full color.** Madeline runs, jumps and climbs
through the opening screen — navy sky, green pines, blue snow, red hair. The
clip looks low-framerate because it is assembled from Device Portal
screenshots captured at ~2 fps; the game itself runs smoothly at 50–60 fps
on the console. Audio is silent — FMOD FSB/Vorbis sample decode is disabled
on console because it heap-corrupted on the Series S.

### God of War — boots and renders the forest

God of War is the PC build, running on the same D3D11 path. These are four
separate boots, ordered by how much of the scene each one rendered.

<table>
<tr>
<td width="50%"><img src="docs/proof/gow-forest-01.webp" width="100%" alt="God of War forest, boot 1"/><br/>
<sub><b>1.</b> Scene appears. Heavy black occluders, missing foliage, broken materials.</sub></td>
<td width="50%"><img src="docs/proof/gow-forest-02.webp" width="100%" alt="God of War forest, boot 2"/><br/>
<sub><b>2.</b> Character materials resolve: skin, tattoo, cloth, axe, handprint, bark.</sub></td>
</tr>
<tr>
<td width="50%"><img src="docs/proof/gow-forest-03.webp" width="100%" alt="God of War forest, boot 3"/><br/>
<sub><b>3.</b> Geometry and depth return: denser foliage, layered trees, readable sky.</sub></td>
<td width="50%"><img src="docs/proof/gow-forest-04.webp" width="100%" alt="God of War forest, boot 4"/><br/>
<sub><b>4.</b> Full composite: god rays, layered foliage, character and axe together.</sub></td>
</tr>
</table>

The captures are 256×144 preview stills. They show the scene and the render
path, not final resolution or frame pacing.

### What the evidence does and doesn't cover

Proven: RACCOIN's own menu renders; a RACCOIN run executes with live game
state; God of War boots to the forest and renders a composite frame at preview
resolution.

Not shown: God of War's menu or gameplay, audio for either title, frame times,
long-session stability, save/profile round-trips, or 720p+ output for God of
War. Two titles are not universal compatibility.

### Console fixes behind these frames

- **Native TLS preserved during guest execution.** Without it, RACCOIN's D3D11
  resource creation stalled and the splash alternated with black frames.
- **One stable render target plus a host flip copy.** The guest renders into a
  single target; the host copies it into the Xbox flip chain. This removed the
  alternating-black-frame failure.
- **GC thread adoption.** Unity's collector suspends guest threads. The first
  run died with `Fatal error in GC: SuspendThread loop failed` because it was
  handed a pseudo-handle; the fix adopts the real thread and uses a
  park/verify/resume loop.
- **Native GameInput path.** Keyboard and mouse reach the foreground guest
  through the console's GameInput instead of a desktop-only assumption.
- **Manifest and memory-ledger changes for God of War.** The larger title
  needed host manifest work and a bigger slice of the 5 GB Game package.

## ⚙️ How it works

Nine stages take a Windows `.exe` from bytes to a running game: **Load**
(PE64 loader) → **Bind** (module table) → **Run** (native execution) →
**Fit** (the 5 GB ledger) → **Draw** (console passthrough) → **Hear** (one
mixer) → **Connect** (Steam, Media Foundation, COM) → **Survive**
(exceptions, crash bundles, watchdog) → **Prove** (measured, not promised).

The full walkthrough lives in **[docs/how-it-works.md](docs/how-it-works.md)**.

## 🎮 What boots today

| Game (corpus, gitignored) | Type | Result |
|---|---|---|
| **Cuphead** | Unity, Windows x64, D3D11 | **Native on Xbox Series S.** Main menu, tutorial, overworld, and opening Forest Follies gameplay verified. |
| **RACCOIN** | Unity 6 IL2CPP, Steam, D3D11 | **Playable on console.** Menu, live run, coin physics, HUD progression; 7.2 s capture. |
| **God of War** (PC) | AAA in-house engine, x64, D3D11 | **Boots and renders on console.** The opening forest, across four boots; menu and gameplay next. |
| **Celeste** (v1.4.0.0) | XNA / Mono + FNA (managed .NET) | **Playable on console.** Title, menu, Chapter 1 gameplay; first managed game to run. Audio silent. |
| **Ultra Pool** | Godot 4.3 + GodotSteam (Vulkan) | **Full lifecycle** — scene load → pump → Godot's own quit chain, exit(0) |
| **Go Next (demo)** | Unity IL2CPP | boots, reaches `UNITYMAIN2` |
| **OrTMM** | PyInstaller / commercial | full CRT→WinMain→window→pump lifecycle |
| **BotW-Native (launcher + recomp exe)** | BOTW Wii U static recomp | whole MinGW/SDL3/OpenSSL/glslang binary set loads + `DllMain` clean |
| **GoWLauncher** | Win32 launcher | loads 1/0 — launcher only, not the game above |

**Engine classes covered:** Unity IL2CPP + **mono**, **XNA/Mono via FNA (managed .NET)**,
AAA in-house D3D11, Godot 4.x (Vulkan),
PyInstaller/Python, static-recomp ports, Win32 launchers, GDI+ UI apps,
FMOD-audio games, DirectStorage/Bink/Oodle-shipping titles (honest fallbacks).

**Not yet:** ARM64 and other non-x86 guests; D3D12 AAA titles verified on
hardware (the console path exists, hardware-verification pending); Wwise/Miles-audio
games; save/profile round-trips. See [GAP-MAP.md](GAP-MAP.md). PE32 (x86-32)
titles are staged and run via the host x86-32 JIT (`tools/game-stage.py`,
`src/host/main.cpp`); treat them as experimental and validate on hardware.

## 🖥️ Dashboard (TV) & phone/web dashboard

The launcher on the TV has five screens — cycle with **RB/LB** (or `Tab`):

- **Shelf** — game list (U/D pick, L/R choose the exe when a game has several),
  A launches, Y opens the Steam QR link, R3/F1 toggles gamepad-as-mouse.
  The LAN URL + QR for game transfer is always on screen, and each entry shows
  what the pre-boot scanner found (`[d3d11 OK]`, `[steam-auth]`, 32-bit…).
- **Steam** — QR sign-in, your account, your library, friends, and depot
  downloads with progress ("Downloading Steam depot…") straight into the
  shelf.
- **Settings** — editable rows: default input mode (`auto`/`controller`/`kbm`/
  `pad2kbm`), pad-as-mouse + wheel speed, pad vibration on/off, the **Windows
  version reported to games** (major.minor.build, Win11 personality toggle),
  write-watch GC on/off, Steam link on/off, QR overlay on/off, log tail size,
  frame cap, VSync, render scale, texture tier, shader cache, crash reports.
  Every change persists to `LocalState\settings.ini` and applies to guests
  immediately.
- **Setup** — pairing and the first-run checklist: storage, D3D11, gamepads,
  audio, transfer, shelf, self-test, each one live.
- **Live log** — the same ring the web dashboard shows, streamed from memory.

An in-game quick overlay (Steam social) sits on top of any of them.

The phone/PC web dashboard (open the LAN URL shown on the TV, or scan the QR)
adds a Connect card, the game manager (**upload folder/zip → extract → pick
exe**, per-game args/appid/input, launch/stop/delete), the live log, and the
**same settings editor** (`GET/POST /api/settings`) — all offline-gated in
`tests/test_webxfer.cpp`.

Autodetect the console family (`series_x`, `series_s`, `one_x`, `one_s`) with
`tools/console_type.py detect --console <ip>`; see [docs/console-type.md](docs/console-type.md).

## 🚀 Quick start (Xbox Dev Mode)

No Linux or coding tools required to install a release on your Xbox.

> **New here? Start with the [setup guide](docs/BEGINNER-INSTALL.md) — it walks through every step (Dev Mode, Device Portal, install, game transfer), including what to do with the `dev.cer` file.**

### 1. Install Tiramisu on your console


1. Enable **Xbox Dev Mode** and open **Dev Home**.
2. Go to **Settings → Dev Home** and turn **ON** `"Treat UWP apps as games by default"` *(this gives Tiramisu **5 GB RAM** instead of 1 GB)*.
3. Download **`Tiramisu.msix`** + **`dev.cer`** (normal build) **or** **`Tiramisu-EdgeSpoof.msix`** + **`edge-dev.cer`** (KBM edition, below) from the [latest GitHub Release](https://github.com/xanstomper/Tiramisu/releases).
4. Open your Xbox **Device Portal** in any Windows, Mac, or phone browser (`https://<your-xbox-ip>:11443`).
5. Under **My games & apps → Add**, upload **only** the `.msix` you chose. Do not upload the `.cer` — the current portal has no certificate box. (If the install fails with a signature error, use the command-line installer in the [setup guide](docs/BEGINNER-INSTALL.md), which sends the certificate automatically.)
   *(From a Linux dev PC you can also deploy with `DP_HOST=<console-ip> DP_PASS=<portal-pass> tools/deploy.sh install out/Tiramisu.msix out/dev.cer`.)*

#### The `.cer` file — just leave it alone

The `.cer` is the **signing certificate**, not a dependency or an app. It tells
Xbox to trust the signature on the `.msix`.

**Do nothing with it.** Do not open it. Do not double-click it. Do not install
it on your computer. Do not put it in the Dependencies list. Just leave it in
the same folder as the `.msix`. The command-line installer (`tools/deploy.sh`)
sends it automatically when needed; the portal website does not ask for it.
See the [setup guide](docs/BEGINNER-INSTALL.md) for the full steps.

Correct pairs:

| Package | Certificate |
|---|---|
| `Tiramisu.msix` | `dev.cer` |
| `Tiramisu-EdgeSpoof.msix` | `edge-dev.cer` |

If you mix them, install fails with `0x8007000B` (publisher/signature mismatch).
If the app installs but closes instantly, check that "Treat UWP apps as games by
default" is ON and pull `LocalState\tiramisu.log` through Device Portal.

### 2. Transfer games & play

- **Over Wi-Fi / LAN:** Launch **Tiramisu** on Xbox, scan the **QR code** (or open `http://<xbox-ip>:9127` on PC/phone):
  - **On PC:** Drag & drop a game folder or `.zip`, or select an uncompressed folder.
  - **On iPhone / mobile:** Mobile browsers don't allow folder selection — compress your game folder to a **`.zip`** first and tap **Upload .zip** (or use **Pick Files** / a direct `.zip` URL).
  - **Download directly on Xbox:** Paste a direct ZIP or disc image URL into the LAN dashboard and select **Download on Xbox**. Tiramisu downloads to temporary internal storage and adds the game to the library after it finishes. For an archive, leave room for both the ZIP and the extracted game. The Steam tab downloads games from the signed-in account.
- **External USB SSD or hard drive:** Use a drive that Xbox Dev Mode exposes as
  removable media. Put one folder per game, a complete game ZIP, or a disc
  image in `Games` or `TiramisuGames` at the USB root. Tiramisu checks for
  changes while the launcher is idle. Directly readable games can launch from
  USB. For a ZIP or an item available only through Windows.Storage, open
  **Transfer** in Tiramisu and choose **Download to Xbox**. A ZIP preserves all
  the game files when Xbox limits which file types the app can see on the drive.
  [Microsoft removable storage documentation](https://learn.microsoft.com/en-us/uwp/api/windows.storage.knownfolders.removabledevices)
- **Xbox Device Portal:** Launch Tiramisu once to create its drop folder. Open
  **File Explorer → LocalAppData → Tiramisu's installed package → LocalState →
  TiramisuGames** and upload a complete game ZIP or an ISO. If you already have
  an unpacked game directory there, leave its relative paths in place. Tiramisu
  adds folders and disc images on its next library refresh. It extracts ZIPs
  to `LocalState/games` after the upload settles. After a successful import,
  the archive is kept with a `.imported` suffix so you can remove it to reclaim
  space. Leave space for the archive and the extracted contents.
  [Device Portal file upload](https://learn.microsoft.com/en-us/windows/uwp/debug-test-perf/device-portal-api-core)
- **Mouse games on Xbox (normal build):** use your **Xbox controller (`pad2kbm` right stick = mouse, triggers = click)** or the **Phone Remote Trackpad (`/controls` link on the LAN dashboard)**.
- **Keyboard & mouse (KBM) edition:** the same release ships **`Tiramisu-EdgeSpoof.msix` + `edge-dev.cer`**. It is the experimental Microsoft Edge-identity build that asks the Xbox shell for real hardware pointer input; install it *instead of* the normal package on your own Dev Mode console. It is unsupported and unverified — read [docs/XBOX-MOUSE.md](docs/XBOX-MOUSE.md) before installing. The Edge identity has its own package family name, so games/saves start in a fresh `LocalState`; use `tools/migrate-localstate.py --from-pfn <old> --to-pfn <new>` to move an existing library across.
- **Back up saves before updating:** Open the LAN dashboard → **Saves & Support → Backup Saves (.zip)** before uninstalling/reinstalling Tiramisu, since Dev Mode wipes `LocalState` when a package is removed.

### For developers / maintainers (CLI staging & proof)

```sh
python3 tools/game-stage.py "~/Games/<Title>" --out staging/<Title> --exe <rel.exe>
python3 tools/console.py upload --game staging/<Title> --console <console-ip>
python3 tools/console.py proof  --game staging/<Title> --console <console-ip>
```

`game-stage.py` runs PE32 (x86-32) titles via the host x86-32 JIT and blocks
the remaining unsupported archs (ARM64 today) instead of uploading gigabytes
that cannot start. `--set key=value` stages a per-game `tiramisu.profile.ini`
(e.g. `--set fsb_decode=1` to try FSB5 audio decode on one title); it is the
only settings channel a packaged app can read. Proven titles live in
[docs/title-matrix.md](docs/title-matrix.md), which is generated from
`docs/proof/titles.json` + `proof.json` — `python3 tools/title-matrix.py
--check` fails if a row cites an artifact that is not on disk.

No console on the network? The whole deploy path can be rehearsed offline:
`python3 -m unittest discover -s tests/py_tools` runs `console.py` against a
fake Device Portal over real TLS (CSRF cookie/header, basic auth, multipart
install, batched file upload, launch, screenshot, log fetch, `proof.json`).

Prereqs on the console: Device Portal enabled and **"Treat UWP apps as games
by default" ON** (5 GB limit, not 1 GB). Games you **own**; DRM-free builds
or your own Steam account auth. **No DRM bypass, ever.**

## Per-game tweaks

Give a coding agent the master prompt and a private path to your Windows
game files. It identifies the real executable, tests a profile or scoped
runtime fix, and packages the result for a pull request. The guide includes
lessons from Cuphead, RACCOIN, Celeste, Sekiro, God of War, and Ultra Pool,
plus model picks for November 28, 2026.
[Copy the per-game tweak master prompt](docs/game-tweak-master-prompt.md)

## 🔨 Build from source (Linux)

```sh
tools/build-test.sh    # full offline gate: 78 stages, real PE guests executed
tools/build-host.sh    # the UWP host cross-build (clang-cl + lld-link)
tools/release.sh       # host once, then BOTH packages:
                       #   out/release/Tiramisu.msix + dev.cer
                       #   out/release/Tiramisu-EdgeSpoof.msix + edge-dev.cer
tools/pack.sh          # one flavor only; EDGE_SPOOF=1 for the KBM package
```

Needs: LLVM 19 (`clang-cl`, `lld-link`), xwin splat at
`~/.cache/uwp-crossbuild/xwin`, `makemsix`, `osslsigncode`, and the
uwp-crossbuild wrapper (defaults to `~/gow-uwp/ref/uwp-crossbuild`; override
with `UWP_CROSSBUILD`). Python + Pillow for the branding assets
(`package/branding/` is the source of every packaged logo; regenerate with
`python3 tools/gen-assets.py`).

The gate is the contract: it builds `src/trt/*.cpp` into `libtrt.a`, links
every suite against it, and executes real PE images through the loader. A
failure is a red gate, never a skipped test.

## 📊 Status

> Every layer is "done" only when a test or a console run proves it.
> Failures are **visible and named** — never silent.

The per-layer table (loader, EH, corpus, import coverage, graphics, audio,
Steam, …) lives in **[docs/status.md](docs/status.md)**.

## 🗺️ Roadmap

- **M0 console PoC — done (2026-11-19).** Signed MSIX deploys; RACCOIN
  reaches its menu, starts a run and plays; God of War boots and renders the
  forest; Celeste boots and renders its title screen. Evidence:
  [Console proof](#console-proof).
- **M1b — Celeste gameplay — done (2026-11-21).** Menu navigation, level
  entry and Chapter 1 gameplay verified on console. Console audio still to
  restore (FSB/Vorbis decode currently disabled due to a heap-corruption
  fault in the Series S AppContainer).
- **Offline surface — current.** Corpus imports now bind 100% real with an
  empty gap worklist, the ABI ratchet is green, and the previously
  named-silent families (winmm devices, ACM codecs, Media Foundation, Steam
  lifecycle, oleaut32 ordinals, D3D12 root signatures) are driven through
  their real contracts in suites 50–58.
- **M1 front end + sustained play — in progress.** God of War's normal
  front-end/menu path; RACCOIN soak test and frame-time capture; audio and
  save validation.
- **M6 Steam library — console-verified 2026-11-24.** QR sign-in, WebAPI
  library, CM/CDN depot download all worked on Xbox Series S: HoloCure
  (2420510) downloaded through PICS appinfo + per-CDN auth token and appeared
  on the shelf ready to play.
- **Any-game breadth** — x86-32 PE32 loader + translator ladder; streaming
  maps; IOCP/dstorage; D3D12 hardware verification (see [GAP-MAP.md](GAP-MAP.md))
- **Audio breadth** — MP3/ADPCM/FSB decoders for FMOD; Wwise; Miles

## 🧱 Rules of the road

- Games you **own**; DRM-free builds or your own Steam account auth.
- **No DRM bypass, ever.** No Xbox security bypass. No game files or
  credentials in the repo.
- MIT for our code; vendored third-party keeps its licenses
  (see [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) and vendored dirs).

## 💬 Community & Reporting Issues

- **Setup help, compatibility reports, clips, dev bridges:** use [GitHub Discussions](https://github.com/xanstomper/Tiramisu/discussions).
- **Game doesn't boot or crashes?** On the LAN dashboard open **Saves & Support → Download Debug Bundle (.zip)** and attach it to a [Game Compatibility Report](https://github.com/xanstomper/Tiramisu/issues/new?template=game-compatibility.yml) or [Bug Report](https://github.com/xanstomper/Tiramisu/issues/new?template=bug-report.yml).
- **Want to contribute?** See [CONTRIBUTING.md](CONTRIBUTING.md) and [GAP-MAP.md](GAP-MAP.md) for active bridge & runtime work items.

## 📚 Documentation

| Doc | Contents |
|---|---|
| [docs/03-evidence.md](docs/03-evidence.md) | what is proven vs assumed — every fix traces to a measurement |
| [docs/04-support-roadmap.md](docs/04-support-roadmap.md) | the walls between "a few titles boot" and "any PC game runs", ranked by library share |
| [docs/support-matrix.md](docs/support-matrix.md) | auto-generated, measured per-title `real / recorded / named-silent` import coverage |
| [docs/gap-worklist.md](docs/gap-worklist.md) | auto-generated gap list (currently empty) — the next thing to implement if it is not |
| [docs/console-type.md](docs/console-type.md) | `tools/console_type.py` console-generation autodetect (Series X/S, Xbox One X/S) |
| [docs/xbox-one-family.md](docs/xbox-one-family.md) | Xbox One / One S / One X support map — hardware, manifest capabilities, test matrix |
| [docs/promo-reel.md](docs/promo-reel.md) | 60-second setup/promo shot list and capture recipe |
| [docs/known-issues.md](docs/known-issues.md) · [docs/troubleshooting.md](docs/troubleshooting.md) | measured limitations, and how to get unstuck |
| [docs/proof/](docs/proof/) | console captures: Cuphead menu and Forest Follies clip; RACCOIN menu, run and clip; four God of War boots; Celeste title, menu, greyscale test and gameplay |
| [docs/how-it-works.md](docs/how-it-works.md) | the nine stages: load, bind, run, fit, draw, hear, connect, survive, prove |
| [docs/status.md](docs/status.md) | per-layer status table (PASS / BUILT / console-verified) |
| [docs/XBOX-MOUSE.md](docs/XBOX-MOUSE.md) | the experimental keyboard & mouse (Edge identity) edition |
| [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) | vendored components, licenses and clean-room design sources |
| [GAP-MAP.md](GAP-MAP.md) | live gap table, W-lanes, dependency order, triggers |
| [CHANGELOG.md](CHANGELOG.md) | version + change history |

---

<div align="center">

**🍰 Tiramisu** — because the console already has the hardware; it just needed
the cake.

*Built for Xbox Dev Mode. Homebrew the honest way.*

⭐ Star this repo if you like native-speed PC games on Series X|S.

</div>

---

## Star History

[![Star History Chart](https://api.star-history.com/svg?repos=xanstomper%2Ftiramisu&type=Date)](https://star-history.com/#xanstomper/Tiramisu&Date)
