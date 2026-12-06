# Third-party notices

This repository contains software from multiple upstream projects. Each file
retains its applicable header and license. This inventory does not replace
those licenses or create a new umbrella license for the repository.

## Core projects

| Component | Upstream | License location |
| --- | --- | --- |
| Xenia Canary emulator core | `xenia-canary/xenia-canary` | `app/src/main/cpp/xenia-canary/LICENSE` |
| Selected Xenia Edge fixes | `has207/xenia-edge` commit set in `docs/EDGE_AUDIT.md` | Xenia Edge BSD-3-Clause upstream license |
| aX360e Android integration | `aenu1/ax360e` | Per-file SPDX headers; original source tree |
| Wunkolo ARM64 backend lineage | `Wunkolo/xenia`, `arm64-backend` | Xenia BSD-3-Clause lineage |
| adrenotools | `bylaws/libadrenotools` | `app/src/main/cpp/libadrenotools/LICENSE` |
| liblinkernsbypass | libadrenotools dependency | `app/src/main/cpp/libadrenotools/lib/linkernsbypass/LICENSE` |

## Vendored dependencies

The Xenia Canary `third_party/` tree contains recursively vendored source.
License files remain alongside each dependency. Important examples include:

- AES 128, Capstone, cxxopts, discord-rpc, and disruptorplus;
- DirectX-Headers and DirectXShaderCompiler;
- FFmpeg, FidelityFX CAS/FSR, glslang, ImGui, and SDL3;
- SPIR-V Headers/Tools, Vulkan-Headers, and VulkanMemoryAllocator;
- `libusb`, `pugixml`, `snappy`, `xxhash`, `zarchive`, `zlib-ng`, and `zstd`;
- `fmt`, `tomlplusplus`, `rapidjson`, `rapidcsv`, `date`, `utfcpp`, and
  `xbyak`/`xbyak_aarch64`.

Where a dependency contains multiple licenses or platform-specific notices,
the files below `app/src/main/cpp/xenia-canary/third_party/<dependency>/`
control the applicable use.

## AI-lab material

The fork is explicitly AI-assisted and experimental. AI assistance does not
remove or replace upstream attribution, copyright, licensing, or review
requirements. The provenance of Canary and Edge source is recorded separately
in `docs/UPSTREAM_PROVENANCE.md` and `docs/EDGE_AUDIT.md`.

No Xbox firmware, BIOS, game, disc image, save state, title update, or
copyrighted console payload is included by this project.
