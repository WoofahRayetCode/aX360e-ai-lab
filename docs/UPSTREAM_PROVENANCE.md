# Upstream provenance

This fork starts from `aenu1/ax360e` commit
`f1ae5e7e257b72e77038d7518e6bdf995462b5a1` (the upstream v1.21 source
state).

The vendored Xenia Canary tree is recorded by
`app/src/main/cpp/xenia-canary` with aX360e Android changes applied. Its
upstream source baseline is:

- Repository: `xenia-canary/xenia-canary`
- Branch: `canary_experimental`
- Commit: `2372a54105d9d598ab5bc7ba94a72ef1bea4b271`
- Upstream tree: `01239e1829dffc5c11bdd0d87f9c622e3550615f`
- aX360e v1.21 vendored tree: `d72e247aec1b89b2e3bec8414608a181c6b55cae`

## Android patch boundary

`patches/canary-android-baseline.patch` is the 104-file source delta between
the recorded upstream tree and the v1.21 vendored tree, excluding
`third_party/`. It contains the Android, ARM64, Vulkan, storage, threading,
and build integration changes that a future Canary replacement must preserve.

The patch can be checked against the v1.21 vendor tree with:

```sh
git apply --check --reverse \
  --directory=app/src/main/cpp/xenia-canary \
  patches/canary-android-baseline.patch
```

The command above must be run from the repository root. A future sync should
apply the reviewed patch series to a fresh copy of the selected Canary tree,
resolve conflicts against the new upstream APIs, and update this document with
the new pin.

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
