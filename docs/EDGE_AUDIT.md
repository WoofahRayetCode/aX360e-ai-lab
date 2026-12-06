# Xenia Edge audit

## Scope

Xenia Edge head
`057c0b54e989a058cc15ad9ab1b29c56dfacd0eb` was audited against the pinned
Xenia Canary commit
`b18fd867d33a3045a7611fc222a9baca85982454`.

The branches are substantially diverged: Edge has 2,756 unique commits and
is 87 commits behind this Canary snapshot. A full merge would combine
networking, UI, desktop, JIT, kernel, and GPU work that cannot be reviewed or
tested as one Android change. This fork therefore uses isolated patches only.

## Selected patches

| Edge commit | Change | Android rationale |
| --- | --- | --- |
| `057c0b54e989` | Return `E_OUTOFMEMORY` from `XamAlloc` when the guest heap is full | Correct guest-visible failure instead of success with a null pointer |
| `711df2f76ced` | Stop reads past the end of truncated ISO images | Prevent mapped-memory overreads when a user supplies a damaged image |
| `681f684ddbfe` | Avoid division by zero for empty XMA output buffers | Audio/host crash prevention |
| `c3ac2e32addc` | Mark a thread terminated after waiting in `DllMain` | Correct thread state after an exit-time wait |
| `f31ea6eb1f0d` | Refuse to release an already-free heap page | Memory-corruption guard |
| `391d22528f22` | Give memexport pixel shaders the guest pixel position | Correct rendering under resolution scaling |
| `5317a8348bcd` | Cache the Vulkan present pipeline by swapchain format | Avoid per-frame pipeline rebuilds and presentation waits on mobile |
| `6b865de90d85` | Shrink the Vulkan ZPD counter sink | Reduce unused counter-buffer allocation |
| `0156a3e75650` | Set `VSCR[SAT]` after A64 saturating vector instructions | ARM64 CPU correctness |
| `aafd1d4386a5` | Honor the low-priority PPC thread hint as a delay | Reduce busy-spin battery/CPU use |
| `657546ab02fa` | Report write time as FATX access time | Correct guest file metadata |

The exact patch is `patches/xenia-edge-selected.patch`; SHA-256:
`346ee4fdbaeb06e355b0f60256f28aee2d177ace24b7ca7f30a6c1bc662fa30c`.

## Deferred

The audit intentionally excludes:

- Edge Live/network relay, public session, invitation, and Discord work;
- desktop Windows, Linux, and macOS UI/clipboard changes;
- broad CPU/A64 architectural rewrites and debugger work;
- GPU patches requiring a larger Edge-only pipeline or tracing context;
- conflicts around shared-memory invalidation, A64 stackpoints, MMIO handling,
  XAM UI, and ZArchive host-path support.

Examples of useful but deferred candidates are
`dc137beaef89` (CPU shared-memory invalidation), `5f9aa80c56af`
(fixed-point shader conversion), `2c64043e3011` (A64 stackpoints), and
`0eca97ae17d3` (memory-fault handling). They overlap with substantial Edge
context and did not apply cleanly.

## Validation boundary

Every selected commit passed `git apply --check` against the pinned Canary
plus aX360e Android patch, and the complete Android native/Java debug and
signed release builds passed with the set. Runtime game compatibility still
requires device-specific testing; compile success is not presented as proof
of rendering or gameplay parity.
