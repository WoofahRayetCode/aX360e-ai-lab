# Ninety-Nine Nights status

The current branch restores the A64 multiply-add/subtract semantics adapted
from [Xenia Edge commit 9804846](https://github.com/has207/xenia-edge/commit/9804846f427f3fb4d1c4b4348383c91ede91666c).
It also adds scalar and vector regression tests. With the device-specific
shader fallback described below, N3 has reached gameplay on the tested phone.
This is not a claim of full rendering accuracy or playable performance.

## Historical evidence

An earlier local investigation reported that `Ninety-Nine Nights` (title ID
`4D5307DB`) reached **Select Character** on the
`io.github.woofahrayetcode.ax360e.debug` Android package, version
`1.21.0-ai.3-debug`. The session recorded APK SHA-256
`305a949abb46e20f5eef6ee3334e943dcf60341152763825f89c48f3e57db5e9`;
the APK itself was subsequently overwritten. The next A-button input returned
to the title screen. Mission loading and gameplay were not verified.

The previous analysis associated the A64 FMA change with removal of a recurring
guest null read at `0x82258D2C`. It also found that direct GPU read-pointer
and status handling accompanied the disappearance of a post-intro watchdog.
The same build included a Mali vertex-memexport compute fallback, but retained
logs did not establish that N3 dispatched it. The exact vblank `#37801` log
was not retained for independent reinspection.

That historical build also included changes not present in this branch,
including the Mali compute patch. Do not equate this branch or the published
`ai.2` release with the historical test build. The currently installed
`xendroid.compose.fork` is a different package, not that test.

## Current device investigation

The original black-screen run reported a GPU watchdog with `CP_RB_RPTR=0`
and `CP_RB_WPTR=0xE27`. The current branch now publishes completed primary
packets and periodically writes the actual read pointer back to guest memory.
On an MT6991 / Mali-G925 phone, debug APK SHA-256
`b4f2acbc724e5674f3603014700c769798c01cc2983d77349e96a90d73c3df31`
rendered the title and a post-title scene, but subsequently stalled on black:
the watchdog reported a nonzero, unchanged read pointer `0xB74` and write
pointer `0xB8F`. This demonstrates better visibility of progress, **not a
gameplay fix**. Neither character selection nor gameplay was verified in
this run. The updated overlay was visually inspected in the editor on this
phone; all default controls were within the visible area.

A second run with long-wait diagnostics (APK SHA-256
`784ebb26788d5135f6a25c57567e388606a37f476d12654492232405c2e61f10`)
again stalled with a GPU watchdog, this time at `RPTR=0x2870`,
`WPTR=0x288B`. No prolonged `WAIT_REG_MEM` diagnostic was recorded in the
captured log. The GPU command thread remained runnable, but an attempted
native backtrace was blocked by debugger compatibility, so the exact packet
or function responsible remains unknown.

## Source comparison and native sampling

The local Canary clone at `fc87e0269995cb19aaeed8db97e9250c2aecc917`
and Edge clone at `9e0c1df641455f861803ac966ec89ff864af051c` were
compared with the Android vendor tree. On another stalled run, a GPU command
thread sample was inside the Mali driver (`libGLES_mali.so`, ELF offset
`0x1f81680`); a later sample contained Xenia's native exception handler and
the same driver address in its signal context. The debugger itself can affect
signal handling, so these samples do not establish the underlying fault or
prove that a signal loop causes the stall.

The Android POSIX exception handler returned even when no handler claimed a
signal. The backport of [Xenia Edge commit 2f6f46b](https://github.com/has207/xenia-edge/commit/2f6f46b5fd105ac50b208bd9912c9ab2a285ad33)
restores the original disposition for unhandled SIGSEGV and SIGILL to avoid
retrying the fault indefinitely. It exposed the native crash described below;
signal chaining on other Android configurations still needs validation.

Three `Vulkan shared memory: Invalid upload range` errors appeared before
the watchdog in multiple runs. Canary's upload check deliberately rejects
inaccessible guest pages; bypassing it is unsafe and the cause of those
requests remains unknown. The Android tree already contains Canary's
`f9431eb` wait for data-producing async draws and `1d8489b` memexport readback
change. Both newer clones still contain a TODO for vertex memexport on GPUs
without vertex pipeline stores, so they do not supply a ready-made Mali
fallback. N3 use of that path is not yet demonstrated.

## Confirmed native fault: Mali shader compiler crash

With Edge's signal fix applied, the "GPU hung" black screen became a
clean native crash. Logcat reported `Unhandled host signal 11` (`SEGV_MAPERR`,
fault address `0x18`) on the `GPU Commands (0)` thread. The tombstone shows the
fault inside the Mali driver's shader compiler (`libGLES_mali.so`,
`cmpbe_v2_compile_multiple_shaders`), called from:

- `VulkanPipelineCache::EnsurePipelineCreated` (`vkCreateGraphicsPipelines`)
- `VulkanPipelineCache::ConfigurePipeline`
- `VulkanCommandProcessor::IssueDraw` (`PM4_DRAW_INDX`)

The earlier "hang" was therefore the Mali compiler crashing on one translated
pipeline while Xenia retried the faulting instruction forever. The audio
thread kept running, producing sound with no picture. A driver crash cannot be
recovered safely, so the fix must avoid the SPIR-V pattern that triggers it.

`patches/n3-mali-diagnostics.patch` adds:

- the Edge signal fix, allowing Android's original crash handler to run;
- Vulkan SPIR-V dumping through the existing `dump_shaders` setting
  (previously D3D12-only), as `shader_<hash>_<modification>.vk.bin.<stage>`;
- `log_vulkan_pipeline_creation` (`[Vulkan]`), which logs each pipeline's
  guest VS/PS hashes to logcat synchronously before driver compilation;
- feature-aware shader selection and cache filtering, described below.

To identify the shader, enable both settings, reproduce, then take the last
`Creating pipeline` line before the native crash and disassemble the
matching dumped SPIR-V.

### Shader fallback and gameplay

The failing pipeline used vertex shader `042C86DEF618210F`, modification
`0000000020000001`, which emitted `ClipDistance` even though the tested
Mali-G925 reported neither `shaderClipDistance` nor `shaderCullDistance`.
An initial experiment disabled guest clip planes and shader storage together,
so that experiment alone did not isolate the cause.

The Vulkan backend now drops only clip or cull distances unsupported by the
device, warns about the approximation, and excludes incompatible stored
shader and pipeline variants. An AND vertex kill requiring unsupported cull
distances is ignored instead of being changed into a more aggressive OR kill.
Supported devices retain native distances and receive the required SPIR-V
capabilities. Unsupported clipping or culling may cause visual artifacts.

On the MT6991 / Mali-G925 phone, debug APK SHA-256
`da1660f24824506f3c9735d923d9b4c5ecfb1321af3ea4e143f93ed8b8518e5d`
reached the mission and rendered live gameplay with `store_shaders = true`
and no experimental clip-disable setting. The affected shader compiled as
modification `0000000000000001`. Testing was muted; sustained gameplay,
visual accuracy and devices supporting native clip/cull distances remain
unverified.

## Audio investigation

During muted diagnostics, AAudio received regular guest blocks but its queue
frequently ran empty in gameplay, reaching roughly 50–70% gaps in some
one-second intervals. Clipping was negligible and the AAudio stream reported
no xruns in those intervals. This points to an emulation-side production or
scheduling bottleneck, not proof of a faulty phone speaker. The old XMA
decoder also had substantial gaps; the observations do not justify changing
the default decoder.

After restoring `mute = false`, the N3 intro produced nonzero decoded and
AAudio output peaks (about 0.07–0.19 of full scale), with driver gain 1.0.
Android showed an active, unmuted stream routed to the speaker. A separate
short AAudio test signal also wrote and consumed 16,000 frames. These checks
show that the game and emulator can produce a signal and Android accepts it.
The user subsequently confirmed hearing N3 after unmuting. Audio quality
during sustained gameplay still needs listening-based validation.

In a subsequent heavy-enemy scene, several one-second intervals had roughly
24–34% guest queue gaps, with no reported AAudio xruns and negligible clipping.
The installed debug build compiled the native emulator without optimization
(`-O0` by default), so its performance may not represent an optimized build.
An optimized debug APK can be built with
`./gradlew :app:assembleDebug -Pax360eOptimizedDebug=true`; this retains the
debug package and generates native symbols but enables native `-O2`. A small
downmix-only benchmark ran faster with optimization, but it does not measure
the guest audio producer or gameplay. The optimized APK has not yet been
compared in the same gameplay scene, so an audio improvement is unconfirmed.

The ARM downmix now uses the same left/right rear-channel order as the
existing non-ARM path. The audio pump can catch up by a bounded amount after a
delay, and AAudio fades gaps to silence instead of replaying a short block.
These changes cannot recreate missing guest audio. AAudio now honors `mute`;
the earlier silent diagnostic run intentionally had that setting enabled.

For diagnosis, `apu_aaudio_log_stats = true` reports queue gaps, clipping,
source and output sample peaks, driver gain and mute state once per second.
The source peak is measured after downmixing and before gain; the output peak
is measured after mute. These are levels only, not recordings.

### Similar reports in other games

- [game-compatibility#611](https://github.com/xenia-canary/game-compatibility/issues/611)
  lists N3 (`4D5307DB`) as gameplay on desktop D3D12 but requiring
  `clear_memory_page_state = true`; texture corruption after mission load is
  cleared by F5. Try this setting once the compiler crash is avoided.
- [xenia-canary#1093](https://github.com/xenia-canary/xenia-canary/issues/1093)
  (UFC Undisputed 3) shows the same `Invalid upload range` errors, caused by
  oversized memexport streams; its proposed fix clamps each stream to the
  committed allocation. N3's invalid ranges occur earlier and the command
  processor keeps running afterwards, so they are a separate issue.
- No Mali- or Android-specific N3 reports were found.

## Next validation

1. Check sustained gameplay and visual artifacts, including the desktop report
   of texture corruption and its `clear_memory_page_state` workaround.
2. Compare audible output on this phone and another title or device; investigate
   remaining audio starvation and performance without assuming the decoder or
   speaker is responsible.
3. Exercise native clip and cull distance paths on a supporting GPU and test
   other games affected by the conservative fallback.

The historical GPU investigation was inspired by
[XenDroid Mali](https://github.com/DEGROUCHO/xendroid-mali/tree/79439d178f3de54bca601fb11c37334dde666b50)
and compared with
[Xendroid-Plus](https://github.com/phforner0/Xendroid-Plus/tree/c21c84b).
Desktop [Xenia compatibility reports](https://github.com/xenia-project/game-compatibility/issues/595)
are useful controls, not evidence of Android behavior.
