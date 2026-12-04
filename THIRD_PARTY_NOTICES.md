# Third-party components and notices

One file for everything third-party in this repository: what is vendored
(and under which license), and which components are clean-room rewrites
mapped from other projects (with the notices those licenses require).

## Vendored components

Vendored, with licenses preserved in their directories:

| Component | Where | License | Why |
|---|---|---|---|
| miniz | `src/host/vendor/` | MIT | PNG inflate, zip (phone transfer) |
| Zstandard | `third_party/zstd.h`, `third_party/zstddeclib.c` | BSD-3-Clause | Decoder-only Zstd 1.5.6 for Steam `VSZa` depot chunks |
| stb_image | `src/host/vendor/stb_image.h` | public domain / MIT | image-format fallback loader |
| mojoshader | `third_party/mojoshader` | zlib | GLSL → HLSL translation |
| d3d8to9 | `third_party/d3d8to9` | MIT | D3D8 semantics reference for the d3d8 bridge |
| gl4es | `third_party/gl4es` | MIT | OpenGL surface semantics reference |
| FNA | `third_party/fna-src`, built as `Microsoft.Xna.Framework` 4.0.0.0 in `third_party/fna/out` | MS-PL | XNA 4.0 reimplementation; Celeste's XNA stack under Mono (Path B) |
| FNA3D | `third_party/fna3d-src`, built in `third_party/fna3d/out` | zlib | FNA's 3D renderer (OpenGL offline; D3D11 adaptation is a later step) |
| FAudio | `third_party/faudio-src`, built in `third_party/faudio/out` (Linux, SDL2) and compiled into the UWP host (`third_party/faudio/uwp/`, XAudio2) | zlib | FNA's XAudio2 reimplementation (audio-device dependency; FNA audio backend on the console) |
| Mono 6.8.0.105 | `third_party/mono` (Ubuntu noble `.deb`s, extracted, never installed); `third_party/mono-uwp` (stock 6.8.0.105 source built as a static UWP lib, incl. a TEB fallback typedef from the Unity mono fork) | MIT | Embedding headers + SGen runtime for `src/trt/mono_host.cpp` (shared lib on Linux, static lib on UWP) |
| stb_vorbis | `src/trt/vendor_stb_vorbis.c` | public domain | Ogg Vorbis decoder (v1.24) for FSB5 sample playback in the FMOD Studio bridge |
| dr_mp3 | `src/trt/vendor_dr_mp3.h`, `vendor_dr_mp3.c` | public domain / MIT-0 | MP3 decoder (v0.7.5) for FMOD payloads; closes the last common legacy-FMOD container class |
| TriMO-FSB5 Vorbis setup packets | `src/trt/fsb_vorbis_setups.h` | Apache-2.0 | FSB Vorbis setup-header packets for the 2 CRC32s Celeste banks need (fork of python-fsb5, MIT) |

Everything else in this repository is original code, MIT licensed — see
`LICENSE`. D3D9/D3D8/DDraw bridges follow the published semantics of
D3D9On12 and cnc-ddraw (both MIT) without shipping their code.

No game files, game assets, SDK binaries, or credentials are committed.

## Design sources (clean-room rewrites)

## DesktopMode_uwp / Win32Bridge — Pedro1234-code (Pdawg11239)

Source: https://github.com/Pedro1234-code/DesktopMode_uwp (`Win32Bridge/`)
License: MIT — Copyright (c) 2023 Pdawg11239

Win32Bridge is an experimental compatibility layer that runs native Windows
x64 applications inside a UWP shell on Windows and Xbox Developer Mode. Its
design was studied and the following Tiramisu components are clean-room
rewrites **mapped from** it (new code, Tiramisu conventions: u16 strings, VFS,
resource bridge, Win64-ABI thunks — no source is copied verbatim):

| Tiramisu | Derived from (Win32Bridge) | What was taken |
| --- | --- | --- |
| `src/trt/bridge_actctx.{h,cpp}` | `Bridge/ActivationContext.{h,cpp}` | Activation-context model: manifest identity/dependency/run-level/supportedOS/WindowsSettings parsing, per-thread activation stack with cookies, process-default context, `QueryActCtxW`/`QueryActCtxSettingsW` information classes |
| `src/trt/shell_link.{h,cpp}` | `Bridge/ShellLinkReader.h` | MS-SHLLINK reader hardening rules: size cap, CLSID check, bounded reads, LinkInfo local-path assembly, StringData order |

Full MIT text follows (required by the license):

```
MIT License

Copyright (c) 2023 Pdawg11239

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```
