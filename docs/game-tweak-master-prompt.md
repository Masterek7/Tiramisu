# Per-game tweak master prompt

Give this prompt to a coding agent when a Windows game needs a Tiramisu tweak.
It takes the agent through the title's real launch path, the smallest change
that improves it, a before-and-after test, and a GitHub pull request. Use a
working copy of your game and point the agent to its private path. Start with
the problem you see on the Xbox and the last version that worked, if known.

- Provide the game edition or storefront, its version, and the path to the
  Windows installation. Include the executable if you know which one starts
  the game. The agent can identify it from the files if you are unsure.
- Include the Xbox model, Tiramisu version, and how you installed the game.
  A short clip or a redacted log makes black screens and input issues easier
  to reproduce. Keep the game, full logs, and account details private.
- Use an agent that can read your checkout and game files, run a terminal,
  and build the repo. Add access to your own Xbox Device Portal when you
  want console validation. An agent with Linux access can still prepare a
  profile and an offline-tested PR for a console tester.

## What existing tweaks teach us

| Title | What to carry into the next tweak |
| --- | --- |
| **Cuphead** | Reproduce the title's actual window and backbuffer sizes. The Win32 client area and DXGI buffer needed separate checks, and delivering the initial window size unlocked the 1280×720 buffer. The title's `kbm` input override is a separate choice. The 0.2.5.12 gameplay run used paired keyboard input. Physical controller and audio coverage for that run remain unverified. [0.2.5.12 test record](proof/xbox-series-s-2026-11-28-cuphead-720p-02512.json) |
| **RACCOIN** | Preserve a Unity IL2CPP game's full payload and writable guest save directory. RACCOIN exposed a title-specific save-directory requirement alongside shared Unity threading, D3D11 presentation, and input fixes. The original menu and changing run score proved progress. [Boot and input change](https://github.com/xanstomper/Tiramisu/commit/a0c6a30) · [Console evidence](../COMPATIBILITY.md#raccoin-unity-6-il2cpp-steam) |
| **Celeste** | Keep the managed entry point's sidecar and content with the game, and verify the Mono/FNA path. A GPU lookup-table readback traced the greyscale frame to an RGB PNG decoder defect. The fix belonged in the image decoder. Console audio is a separate test. [PNG fix](https://github.com/xanstomper/Tiramisu/commit/e776951) · [Console evidence](../README.md#celeste--playable) |
| **Sekiro** | Verify archive staging before modifying a bridge. One console run named a missing staged file, and a separate run justified repairing Windows `VirtualAlloc` commit behavior. For a screen with block glyphs, compare an actual frame, API trace, and known-good behavior before treating a nearby renderer error as the cause. [Console trace](console-validation.md#named-blockers-from-the-same-session-fail-visible-not-hidden) · [Allocation fix](https://github.com/xanstomper/Tiramisu/commit/44c2eda) |
| **God of War** | Track app memory separately from guest allocations. The captured forest scene establishes partial rendering. The title menu and sustained play require their own evidence. [Console captures](../README.md#god-of-war--boots-and-renders-the-forest) |
| **Ultra Pool** | The documented profile provides an example of a frame-cap setting. In a console run, the Vulkan path presented one frame and stalled. A Present counter alone cannot demonstrate visible progress. [Profile example](game-profiles.md#known-game-profiles) · [Console trace](console-validation.md#named-blockers-from-the-same-session-fail-visible-not-hidden) |

## Model picks for November 28, 2026

Pick one agent with access to the files and tools you need. Start with the
faster model for executable selection, profile edits, and repeatable tests.
Use the deeper model for an unexplained crash, ABI bug, or renderer problem.
These picks are based on provider capabilities and availability on that date.
The console replay determines whether the tweak works.

| Coding agent | Deep debugging | Fast iteration |
| --- | --- | --- |
| **OpenAI Codex** | GPT-6.2 Astra for native loader, graphics, and memory investigation | GPT-6.2 Sol for staging, profiles, tests, and PRs. [OpenAI release](https://openai.com/index/introducing-gpt-6-2-astra-sol/) |
| **Claude Code** | Claude Fable 5.2 when available for cross-layer faults, or Claude Opus 5.5 for long-running implementation | Claude Sonnet 5.5 for profiles and tight test loops. [Fable release](https://www.anthropic.com/claude-fable-and-mythos-5-2) · [Opus release](https://www.anthropic.com/claude-opus-5-5) · [Sonnet release](https://www.anthropic.com/claude-sonnet-5-5) |
| **Google Antigravity or Gemini API agent** | Gemini 4 Neon for tracing large code paths and comparing captured frames | Gemini 4 Hydrogen for routine coding and tool runs, where your agent offers it. [Neon release](https://blog.google/innovation-and-ai/models-and-research/gemini-models/introducing-gemini-4-neon/) · [Hydrogen release](https://blog.google/innovation-and-ai/technology/developers-tools/build-with-gemini-4-hydrogen/) |
| **ZCode or GLM-compatible coding agent** | GLM-5.4 on the GLM Coding Plan for a tool-driven runtime investigation | GLM-5.3-Flash for log triage and smaller edits. [GLM-5.4 availability](https://zcode.z.ai/en/docs/qa) · [Flash model guide](https://autoclaw.z.ai/en/models/) |

## Copy the master prompt

```text
Help me build and validate a per-game tweak for this Windows game in Tiramisu
(https://github.com/xanstomper/Tiramisu). Use the original game executable,
logic, and assets through the normal Tiramisu Play path on Xbox Dev Mode.
Deliver the smallest reproducible tweak and a reviewable upstream PR.

Game, edition/storefront, version, language, and DLC/mod state =
Owned Windows game folder or archive accessible to your tools =
Expected game executable or existing Windows launch command, if known =
Xbox model, Dev Mode OS, Tiramisu version and package flavor =
Storage source (LAN, internal, USB, disc, Steam) and console access =
Exact steps, last good build, visible symptom, and available logs/captures =
Input devices and target quality/resolution or performance, if specified =
PR delivery (open a fork PR when ready, or prepare locally) =

Work from what you can inspect. Infer the obvious fields and ask only when
the answer changes the test or requires access I must grant. Keep game files,
saves, account details, private logs, and credentials outside the PR. Respect
the game's existing ownership, entitlement and anti-cheat checks. Keep my
existing work, installed titles and saves intact. Use an isolated Git branch
and a disposable staging directory created outside the game source.

1. Pin the baseline and select the real game.

Record the current upstream base, tested commit, package version/flavor,
Xbox model and OS, game build/edition, and effective launch configuration.
Read the checkout's instructions, CONTRIBUTING.md, docs/game-profiles.md,
COMPATIBILITY.md, and the relevant source files below. Check history for the
same title, engine, API, symptom and prior failed attempts. Reuse a recent
trace if its source revision, game files, and reproduction match.

Inventory the owned install by relative path, size and, where useful, hash.
Start from the same game that works on the PC if a comparison is available.
Identify the actual entry executable, PE machine and CLR flags. Account for
launchers, bootstrap executables, nested retail binaries, shipped DLLs,
delayed and dynamically loaded libraries, runtime/engine payload, language
data, movies, archives, shaders and audio banks. Check the first missing
required file on the actual console mount before editing a loader or VFS.
Check relative paths, case folding, working directory, usable file sizes,
quest/level or language assets, and writable saves/configs. Preserve edition
and dependency layouts when staging. Record which executable was selected
by Tiramisu and which one actually ran. A storefront label or game folder
name tells you very little about the PE that boots.

Use the current checkout's tool help. For a PowerShell host, adapt the shell
examples to its quoting. The following examples use Bash from the repo root.
Set GAME to the private install path and EXE_REL to its relative entry path.

    CASE=$(mktemp -d)
    STAGE="$CASE/ExampleGame"
    python3 tools/game-stage.py "$GAME" --out "$STAGE" --exe "$EXE_REL" --dry-run
    python3 tools/auto-compat.py "$GAME/$EXE_REL" --out "$CASE/imports.json"
    python3 tools/titlebuild.py "$GAME" --check

The first command with --dry-run inspects the candidate. --check on
titlebuild keeps the install read-only. Audit output and the synthesizer's
bootability verdict are hypotheses about routing. Verify that the relevant
imports and payload are reached on the actual launch path. If the offline
harness is built, use its --synth directory mode and, where applicable,
--exe or --exe --run32 for the exact PE. Keep mock-D3D11 and offline results
labelled. Use the managed fixture for a CLR/Mono path when appropriate.

2. Reproduce one meaningful failure and choose a falsifiable next test.

Start from the last known configuration, using a cold start with the exact
game edition and package. If the baseline already fails, log the first
observable divergence. If it already succeeds, define the regression or
optimization you can measure without changing the scene or input. Keep an
attempt table with commit/package, config delta, reached stage, elapsed
time, evidence and result. Change one effective variable per comparison.
Use the shortest deterministic reproduction you can repeat. Reuse staged
assets and the exact package until evidence calls for a new build.

Use the library and launch profile for discovery and selection. Use the
actual /api/status, /api/launch-checkpoint, /api/launch-worker-fault,
/api/launch-api-tail, /api/render-status and a matching screenshot or clip
for console behavior when these endpoints exist in the build. A queued
launch reports acceptance. Follow it through the guest's execution and
the actual response. Note timestamps and reset stale counters or compare
deltas. Use logs around the first relevant error. Treat repeated warnings
and shutdown noise as leads to test. For example, cross-check a rejected
layout against its vertex declaration, compiled signature and a known-good
renderer before editing layout handling.

Choose the earliest confirmed problem from this list and trace its owner.

- Missing tile, wrong executable, or partial install. Check discovery,
  archive extraction, disc/USB permissions, edition payload, chosen game
  path and working directory. Start with game_library.cpp, webxfer.cpp,
  engine_synthesizer.cpp and tools/game-stage.py. Verify the real executable
  selected at launch even when a library override is present.
- Fails before game entry. Distinguish PE validation, relocation, static
  imports, loaded DLLs, image sealing, TLS/DllMain, unwind registration,
  guest CRT and first real game code. Check pe_loader.cpp, images.cpp and
  module_table.cpp. Record the module, symbol or exception and its caller.
  Separate native PE32+, translated PE32, and managed/Mono execution.
- Boots to black, garbled art, or unreadable text. Confirm window size and
  event order, adapter and feature level, actual render API, swapchain,
  guest and present surface dimensions, submissions and visible pixels.
  Compare content reads, shaders, layout, formats, textures, mip/row pitch,
  font atlases, blend/depth state and the final blit. Use frame readback or
  a visible screen. Try the smallest diagnostic that separates absent draw
  work from a bad render target, wrong texture data or lost presentation.
  Label software/WARP runs and preview-only frames with their render path.
- Menu responds poorly or input is absent. Trace host event, chosen input
  mode, guest focus/window, API, edge/packet state and visible action. Check
  released keys/buttons, repeat, focus changes, axes and hot-plug when they
  matter. Distinguish paired remote keyboard, physical keyboard/mouse,
  physical controller and translated input in the evidence.
- Silent audio, missing movies, or level transition stalls. Verify real
  codec, archive/stream access and middleware initialization. Check that
  PCM reaches the output and sound is audible on the tested device. A
  successful audio API call, decoded sample or advancing video clock is
  separate from playback. Track first missing content and save access.
- Allocation or slow frame. Measure app usage and OS limit, guest commit
  and reserve, GPU residency/budget if available, first failing request,
  frame times and archive throughput from the same run. Compare equivalent
  scenes. Driver, renderer and I/O changes can alter these values even
  when the guest heap fits. Keep the OS and console security boundaries.

3. Make the title tweak at the layer that actually changes its behavior.

Start with one supported, reversible per-title setting, launch argument,
input/executable sidecar, or staging adjustment when the evidence points
there. Record the exact file and value and trace it through its parser and
consumer on your route. For a native runtime defect use a focused bridge or
engine change, preserving correct behavior for existing callers. Add a
title-specific code guard only when game-specific behavior is necessary and
an existing configuration path cannot express it. Use the narrowest
identification supported by the evidence, such as edition/build and a
verified executable or payload signature. Prove matching and non-matching
examples. Prefer an existing data/settings path for title policy. Restore
per-launch state on every exit and leave unrelated titles isolated.

For automatic support in the installed app, prove that a clean import
selects the right executable and applies the tweak through normal Play.
Test without any private writable override or development environment
variable. Identify the runtime code that consumes your change. The
tools/fix_db.json rules feed tools/autofix.py, while the dashboard's launch
repair logic lives in src/host/webxfer.cpp. Verify the exact consumer before
claiming that a new rule ships automatically. A documented profile is
ready for manual installation once its recipe reproduces.

Current profile mechanics to confirm against source

- Use tiramisu.profile.ini in the detected game root. The writable
  LocalState/profiles/title-<source-path-hash>/tiramisu.profile.ini layer
  takes precedence over the game-root copy. The hash is based on the
  source path, so copied and disc-backed entries can have different stored
  overrides. Global settings.ini is the base. Record any active permitted
  TIRAMISU_* environment overrides in a development harness.
- In the normal Play path, the host chooses guest input using the global
  default and the library entry before loading the per-title profile. Set
  and verify tiramisu_input.txt or the library/dashboard title input
  override. kbm, controller and pad2kbm select explicit modes. auto falls
  back to the global preference. Test the claimed physical or paired route.
- For arguments use tiramisu_args.txt or INI launch_args. The sidecar
  wins, and a present empty sidecar can suppress synthesized defaults.
  Copy only the arguments this engine/build accepts and keep necessary
  synthesized flags or their behavior. Use steam_appid.txt only for the
  game's genuine AppID and preserve Steam ownership behavior.
- Read and verify the latest effective window, buffer and renderer settings.
  resolution_scale is read when the host creates the swapchain, so a later
  title profile may leave the active buffers at their original size. Confirm
  the Present path for vsync/frame_rate_cap. texture_quality currently
  clamps anisotropy in the built-in D3D12 sampler path. Measure the actual
  consumer before reporting a D3D11 texture or frame-rate change.
- memory_budget_mb configures a guest budget subject to app usage and OS
  limits. File-backed streaming, shader_cache, write_watch, OS personality
  and audio_buffer_ms each need a relevant test. Enable fsb_decode only
  when testing the particular codec path, with its prior console stability
  issues in mind. Keep unrelated overrides out of the candidate profile.

Make content and profile changes in staging first. The non-dry-run
game-stage.py replaces its destination and rewrites/removes profile and
argument sidecars according to the supplied options. Start with a new
destination and preserve any title settings you still need. --exe records
the candidate in staging.json. Use the library selector or include the
correct tiramisu_exe.txt for actual selection. For a folder entry its first
line is the exact discovered relative executable path. For example, after
staging a nested title in Bash:

    printf '%s\n' "${EXE_REL//\//\\}" > "$STAGE/tiramisu_exe.txt"

Validate the original normal Play path again after changing selection.
When re-uploading a changed sidecar, verify the contents on Xbox because
the Device Portal tree uploader skips matching sizes. Use a fresh test
folder or replace the one changed file through the authorized console UI.

4. Run focused tests and prove progress on the actual console path.

For a profile, run baseline, candidate, and rollback when practical. Verify
that the candidate reproduces with only the documented files/values and a
fresh launch. For a source change, add or extend the closest regression
check for the observed behavior and run a known-good control using the same
shared path. Useful starting points include test_engine_synthesizer,
test_universal_profile, test_input, test_d3d, test_d3dx, test_mf_steam_impl
and the appropriate VFS or managed test. Verify the tests present in your
checkout. Use tools/build-test.sh with one writer to tests/out. Record exact
commands, failures, skips, and any pre-existing gate issue verified on base.
The profile audit can help locate usages. Textual references and a green
exit from that script cannot establish that the setting is effective.

If the runtime changed, cross-build and sign the same source you tested.
Read build-host.sh and pack.sh, and use an isolated output directory. For
the standard package on an authorized idle console, the normal flow is:

    tools/build-host.sh "$CASE/build"
    tools/pack.sh "$CASE/build"
    python3 tools/console.py install --msix "$CASE/build/Tiramisu.msix" --cert "$CASE/build/dev.cer"
    python3 tools/console.py packages
    python3 tools/console.py upload --game "$STAGE"
    python3 tools/console.py launch

Use the configured XBOX_IP, XBOX_USER and XBOX_PASSWORD privately. The
launch command starts Tiramisu. Select the exact game and press Play in
the app or use the LAN dashboard's Play action. Record the exact installed
package version and file hash for each comparison. Avoid uninstalling the
user's package or interrupting an unrelated game. If the console cannot be
used, finish the offline verification and mark on-device checks pending.

When the game reaches the test scene, save a private evidence bundle:

    python3 tools/console.py proof --game "$STAGE" --out "$CASE/proof"

Confirm it captured the tested game, scene and package before quoting a
result. If a snapshot fails, record it and use another authorized capture
route. Record the highest independently verified stage for the exact build:

DETECTED     Correct title, actual executable and stage path selected.
BOOTED       Evidence of the guest's engine or main loop, including where
             it stopped. Label any offline ladder rungs separately.
RENDERED     Visible original scene frames. Record text, textures and
             animation and distinguish partial frames from readable menus.
PLAYABLE     Visible responses to real input through a defined gameplay
             sequence. Record which controls, scene, duration and limits.
VALIDATED    Record audio, save/load, transitions, exit/relaunch and an
             agreed longer run in separate fields. Use a disposable save.
OPTIMIZED    Gameplay evidence plus a repeatable performance improvement
             that preserves the target behavior and acceptable fidelity.

Use UNTESTED for missing evidence. Track observed capture FPS, measured
present rate, and actual frame-time measurements separately. Device Portal
screenshots can create a low-FPS clip of a much faster render loop. A
present count during loading can include empty or identical frames.

5. Tune the playable configuration using like-for-like measurements.

Keep the first reproducibly playable configuration as the control. Target
the user's quality and frame-pacing goal on the actual Xbox model. Change
one supported quality, shader, buffering, streaming or frame-pacing option
at a time. Prefer an observed bottleneck and a low-cost probe. Measure a
fixed scene/action, repeat when possible, and retain the before and after
numbers for elapsed startup, frame-time distribution, resolution, app and
guest memory peaks, allocation failures, and visible/audio/input quality.
Separate cold and warm runs. Keep settings that improve the intended metric
and document tradeoffs. Shorten or extend the run based on the measured
failure. If progress stalls, preserve the trace, report the first confirmed
blocker and the best working configuration, and suggest one discriminating
test for the next developer.

6. Prepare and submit the compatibility change.

Ship the minimal profile/sidecar recipe and placement instructions in
docs/game-profiles.md for a tested settings tweak. When source is needed,
include the focused source change and regression check. Explain why the
change belongs in a title profile, an existing title rule, or shared code.
Keep the change limited to what the evidence supports. Update
COMPATIBILITY.md and GAP-MAP.md where affected, and follow the title-matrix
workflow in CONTRIBUTING.md for publishable console evidence. For a matrix
change, update docs/proof/titles.json and regenerate/check with
python3 tools/title-matrix.py and python3 tools/title-matrix.py --check.

Prepare a PR description with these fields:

- Game title/edition, architecture, engine, entry point, and tested hardware
- Reproduction and earliest verified cause, with a small redacted excerpt
- Exact profile/sidecar diff or runtime change, scope, and rollback
- Baseline vs candidate, furthest verified stage, and evidence for each claim
- Test commands and results, known baseline failures, and console coverage
- Measured quality/performance changes and remaining blockers, if any

Review git diff --check and the staged diff. Check all evidence for personal
paths, console addresses, tokens, saves, private logs and game files. Commit
only the code, settings recipe, allowed evidence and docs needed for review.
Fork or use an authorized fork, push the isolated branch, and open a PR
against xanstomper/Tiramisu master if I asked for publication and the account
has access. Use a draft when the change needs console evidence. For example,
with the branch already pushed to your fork and the PR body saved privately:

    gh pr create --repo xanstomper/Tiramisu --base master \
      --head "$GITHUB_LOGIN:$BRANCH" --title "$PR_TITLE" --body-file "$CASE/pr-body.md"

If PR access is unavailable, leave the patch, test results and exact PR
body ready for my fork. Maintainers decide what to merge. In your final
answer give me the PR link or branch, exact tweak files and where to put
them, the best verified result, and concrete remaining blockers.
```

Use the [game profile reference](game-profiles.md), the
[Xbox installation guide](BEGINNER-INSTALL.md), and the
[contribution workflow](../CONTRIBUTING.md) for repository-specific details.
