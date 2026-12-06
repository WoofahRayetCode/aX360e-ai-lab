# Upstream provenance

This fork starts from `aenu1/ax360e` commit
`f1ae5e7e257b72e77038d7518e6bdf995462b5a1` (the upstream v1.21 source
state).

The vendored Xenia Canary tree in `app/src/main/cpp/xenia-canary` is now pinned
to:

- Repository: `xenia-canary/xenia-canary`
- Branch: `canary_experimental`
- Commit: `b18fd867d33a3045a7611fc222a9baca85982454`
- Upstream tree: `845a28111868d5a375fabb4a9855b90590355edf`
- Android patch: `patches/canary-android-b18fd867.patch`
- Patch SHA-256:
  `a2a813332f7466babbc7f7fc04a4687e60c266f6bed600a36af28eabe32e7ec7`
- Selected Xenia Edge patch: `patches/xenia-edge-selected.patch`
- Edge patch SHA-256:
  `346ee4fdbaeb06e355b0f60256f28aee2d177ace24b7ca7f30a6c1bc662fa30c`
- A64 FMA adaptation and regressions: `patches/n3-fma.patch`
- FMA patch SHA-256:
  `113c59ff249d21d536b54a652ab55eb52a97d0c9016bc9a9b45a40947856bc80`
- GPU progress patch: `patches/n3-gpu-progress.patch`
- GPU progress patch SHA-256:
  `36e98b4b36156810e64f45616bfe5a4ec9de4a1136f61ba90fc0adff4d1c7392`
- Mali diagnostics patch: `patches/n3-mali-diagnostics.patch`
- Mali diagnostics patch SHA-256:
  `4eef4a5b4f124d875db22f7e2561dc92a9678f74b444c58b80aa3a13c9849c0a`
- Audio pacing, downmix and regression patch: `patches/n3-audio.patch`
- Audio patch SHA-256:
  `a86a5b3bbe93c3abeb2d4b189bb446012f1b37ca93052de1378840b24d48e8a5`

The recorded v1.21 predecessor was Canary commit
`2372a54105d9d598ab5bc7ba94a72ef1bea4b271`. The update therefore incorporates
367 upstream commits.

## Android patch boundary

`patches/canary-android-baseline.patch` preserves the original v1.21 port
delta for audit purposes. `patches/canary-android-b18fd867.patch` is the
current 100-file source delta between the pinned Canary commit and the
resolved Android port. It contains Android, ARM64, Vulkan, save-state,
storage, threading, UI, audio, and build integration changes.

The patch can be checked against the v1.21 vendor tree with:

```sh
tools/sync_canary_vendor.sh --check
```

The command above clones the exact upstream commit, initializes the recorded
submodules, checks the patch without changing the vendor directory, and is
safe to run from the repository root. After a future merge has been reviewed,
regenerate the patch and run the script without `--check` from a clean vendor
directory.

The selected Edge patch is applied after the Android patch and is documented
separately in [EDGE_AUDIT.md](EDGE_AUDIT.md). The FMA patch follows it and
adapts [Xenia Edge's PPC FMA fix](https://github.com/has207/xenia-edge/commit/9804846f427f3fb4d1c4b4348383c91ede91666c);
see [N3_STATUS.md](N3_STATUS.md) for the runtime evidence and limitations.
The GPU progress patch follows those patches and was inspired by the
[XenDroid Mali investigation](https://github.com/DEGROUCHO/xendroid-mali/tree/79439d178f3de54bca601fb11c37334dde666b50).
It publishes completed primary-ring packets and adds diagnostics for long
GPU memory or register waits; it does not implement the historical Mali
memexport fallback.

The Mali diagnostics patch follows the GPU progress patch. Its signal handling ports
[Xenia Edge commit 2f6f46b](https://github.com/has207/xenia-edge/commit/2f6f46b5fd105ac50b208bd9912c9ab2a285ad33),
which restores the original disposition for unhandled SIGSEGV and SIGILL
instead of retrying the fault forever. It also enables `dump_shaders` for the
Vulkan backend, mirroring Canary's D3D12 behavior, and adds the
`log_vulkan_pipeline_creation` setting. It also avoids unsupported Vulkan
clip/cull distances and filters incompatible cached variants; this is an
approximation, not a complete emulation of those features. Research leads came from
[game-compatibility#611](https://github.com/xenia-canary/game-compatibility/issues/611)
and [xenia-canary#1093](https://github.com/xenia-canary/xenia-canary/issues/1093).

The audio patch follows the Mali patch. It adds bounded pump catch-up, fixes
the ARM rear-channel order to match the existing non-ARM downmix, and adds
focused audio tests. The AAudio driver and gap-fade helper live outside the
vendored tree and are maintained directly in the Android source.

## Vendored dependencies

Xenia Canary tracks its `third_party/` dependencies as Git submodules, while
aX360e stores their checked-out contents directly in the Android repository.
That expansion accounts for more than 42,000 path additions when comparing
Git trees. A sync script must therefore:

1. clone the selected Canary commit;
2. initialize all Canary submodules recursively at the revisions recorded by
   that commit;
3. remove Git metadata from the staged dependency checkouts;
4. replace `app/src/main/cpp/xenia-canary`;
5. reapply and retest the Android patch series.

## Do not modify upstream identity

AI-lab builds are separate from official aX360e and Xenia builds. They use a
distinct Android application ID and signing certificate. The source namespace
`aenu.ax360e` remains in place initially because it is used by Java resources,
JNI entry points, and manifest component declarations; changing it is not a
requirement for separating the installed application identity.
