# Game Profiles — Per-Game Settings Overrides

Use a profile for settings that should apply to one title. For the full
workflow from diagnosing a game to opening a pull request, copy the
[per-game tweak master prompt](game-tweak-master-prompt.md).

## Profile file format

Put `tiramisu.profile.ini` in the detected game root. Use one `key=value` line
per override and put comments on separate lines. Omit settings you want to
inherit. This example requests one frame pacing change:

```ini
# tiramisu.profile.ini
frame_rate_cap=60
```

The launch layers, in order of increasing precedence, are:

1. Global `LocalState/settings.ini`.
2. The title's game-root `tiramisu.profile.ini`.
3. The writable `LocalState/profiles/title-<source-path-hash>/tiramisu.profile.ini`.
   Use the writable profile when the game is on a disc or read-only source.
4. Supported `TIRAMISU_*` environment overrides when present in a development
   environment.

Tiramisu loads the layers at each launch and restores the global settings
after the guest exits. Inspect the effective setting in the code path you
tested. The number of loaded keys just confirms parsing.
[Settings parser and profile layering](../src/host/settings.cpp) · [Launch path](../src/host/main.cpp)

## Launch and input sidecars

| Setting | Current launch behavior |
| --- | --- |
| `tiramisu_exe.txt` | One relative path matching an executable found in the game folder. Verify the final entry executable in the launch log. [Library selection](../src/host/game_library.cpp) |
| `tiramisu_args.txt` | Takes precedence over INI `launch_args` and synthesized flags. Keep arguments the title needs, and remove the sidecar to restore the normal fallback chain. [Argument handling](../src/host/main.cpp) |
| `tiramisu_input.txt` | Set `controller`, `kbm`, or `pad2kbm` for a title, or `auto` to inherit the global preference. The library or dashboard can set the same override. Normal Play reads this choice before applying the title INI. [Input policy](../src/host/input_policy.h) · [Launch path](../src/host/main.cpp) |
| `steam_appid.txt` | The genuine Steam AppID for the installed title. Steam account access is handled separately. [Launch path](../src/host/main.cpp) |

Controller mode passes through a physical controller and can supply a
keyboard-backed gamepad when none is connected. In KBM mode the guest
gamepad route is disabled. Verify the intended input source on the console.
[Input policy](../src/host/input_policy.h)

## Settings to test on the title's route

| Setting | What to measure |
| --- | --- |
| `frame_rate_cap`, `vsync` | Frame pacing on the exercised Present path. `frame_rate_cap=0` requests no cap. |
| `resolution_scale` | Actual guest and output dimensions. The host reads the scale at swapchain creation. |
| `texture_quality` | Anisotropy on the built-in D3D12 sampler path if the title uses it. |
| `memory_budget_mb` | Guest commit and the Xbox's separate app usage and limit. Runtime headroom can lower the effective guest budget. |
| `shader_cache`, `write_watch`, `os_build` | The relevant backend's cache behavior, allocation contract, or version check. |
| `audio_buffer_ms`, `fsb_decode` | Output latency, stability and audible sound. Treat FSB5 decode as an opt-in test for the affected codec path. |

[Presentation and scale](../src/host/swapchain.cpp) ·
[D3D12 sampler settings](../src/trt/bridge_d3d12.cpp) ·
[Launch budget and audio setup](../src/host/main.cpp)

## Known game profiles

These example values are starting points. Include only overrides with a
measured benefit when contributing a profile.

### Ultra Pool

```ini
frame_rate_cap=60
resolution_scale=100
```

### RACCOIN

```ini
frame_rate_cap=60
memory_budget_mb=4096
os_build=19045
```

## Contributing profiles

Submit the exact profile contents or sidecar values and where they belong.
Include the game edition, executable, engine, Tiramisu build and console or
dev host. Record the baseline and candidate results for boot, visible
output, input and any performance claims. Include a rollback that removes
only the tested override. [Contributor workflow](../CONTRIBUTING.md)
