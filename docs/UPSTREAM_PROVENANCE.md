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
separately in [EDGE_AUDIT.md](EDGE_AUDIT.md).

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
