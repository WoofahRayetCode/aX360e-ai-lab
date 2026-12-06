# aX360e AI Lab

Experimental, AI-assisted Android build of the
[aX360e](https://github.com/aenu1/ax360e) Xbox 360 emulator. This fork is for
learning, hobby experimentation, and evaluating what human-directed AI tools
can contribute to emulator integration and maintenance.

This is **not** an official aX360e, Xenia Canary, Xenia Edge, or Xenia release.
It is not endorsed by those projects and carries no compatibility or stability
guarantee.

## Current scope

- Based on `aenu1/ax360e` v1.21.
- Vendored Xenia Canary is pinned to
  `b18fd867d33a3045a7611fc222a9baca85982454`.
- ARM64 (`arm64-v8a`) and Android 9+.
- Separate application ID: `io.github.woofahrayetcode.ax360e`.
- Dedicated signing identity; it installs beside other aX360e builds.
- Ad-free: this fork does not use the upstream author's AdMob IDs or app-open
  ad manager.
- Optional in-game performance OSD with guest FPS, frame-time history, emulator
  CPU usage, resident memory usage, and CPU/GPU temperatures. Enable it under
  **UI → Show Performance OSD** in emulator settings.
- The recorded Xenia Canary baseline and Android patch boundary are described
  in [UPSTREAM_PROVENANCE.md](docs/UPSTREAM_PROVENANCE.md).
- Eleven small, cleanly applicable Xenia Edge correctness and Vulkan fixes are
  included and attributed in [EDGE_AUDIT.md](docs/EDGE_AUDIT.md). The Edge
  branch is not merged wholesale.
- An additional ARM64 FMA adaptation and the remaining Ninety-Nine Nights
  compatibility work are described in [N3_STATUS.md](docs/N3_STATUS.md).

The source does not contain Xbox BIOS files, MCPX data, game packages, ROMs,
or copyrighted game assets. Supply only files that you own and are legally
permitted to use.

## Build

Install:

- JDK 17 or newer;
- Android SDK platform 35;
- Android build-tools 35.0.0;
- Android NDK 27.0.12077973;
- CMake 3.22.1;
- host Ninja and CMake.

The Gradle wrapper downloads the verified official Gradle 8.11.1
distribution. From a clean checkout:

```sh
tools/build_host_shader_tools.sh
export VULKAN_SDK="${RUNNER_TEMP:-/tmp}/ax360e-ai-lab-vulkan-tools"
./gradlew :app:testDebugUnitTest :app:assembleDebug \
  --no-daemon --console=plain
```

`build_host_shader_tools.sh` builds `glslangValidator`, `spirv-opt`, and
`spirv-dis` from the versions vendored by Xenia, plus the exact
SPIRV-Headers revision recorded in `SPIRV-Tools/DEPS`. System shader tools can
be older and lack required flags.

The debug APK is
`app/build/outputs/apk/debug/app-debug.apk`.

For performance testing, add `-Pax360eOptimizedDebug=true` to the debug build
command. This enables native `-O2` optimization while retaining the debug
package and generating native debug symbols; it overwrites the same debug APK.
Optimized code may be harder to step through. Omitting the flag keeps the
normal debug build.

An unsigned release APK can be compiled without signing material:

```sh
./gradlew :app:assembleRelease --no-daemon --console=plain
```

Signed release builds use four `AX360E_*` environment variables described in
[SIGNING.md](docs/SIGNING.md). Signing material must never be committed.

Validate either artifact with:

```sh
python3 tools/verify_apk.py --debug app/build/outputs/apk/debug/app-debug.apk
python3 tools/verify_apk.py --release app/build/outputs/apk/release/app-release.apk
```

## AI assistance

AI tools assist with code search, patch planning, build-system work, source
integration, documentation, and validation in this fork. Contributions and
generated changes are reviewed by the repository owner before release, but
AI-assisted output is not a guarantee of correctness.

The fork exists to explore what is possible when emulator maintenance is
approached as a human-directed AI-assisted hobby project. It should not be
treated as a security, compatibility, or legal review.

## Native test runner

`run_test.py` cross-compiles selected Xenia Catch2 test targets for Android,
pushes them to an attached arm64 device, and stores results below
`t/run_test/`.

```sh
python3 run_test.py
```

Run `python3 run_test.py --help` for target, configuration, NDK, and ADB
options.

## Upstream work and attribution

This project carries aX360e's Android integration, Wunkolo's ARM64 backend
work, Xenia Canary's emulator core, and the licenses of the vendored
dependencies. Upstream links and the original license files are preserved in
the source and in [UPSTREAM_PROVENANCE.md](docs/UPSTREAM_PROVENANCE.md).

Use upstream issue trackers for upstream behavior. Keep AI-lab identity,
build, and Android integration feedback in this repository.
