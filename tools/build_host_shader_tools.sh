#!/usr/bin/env bash

set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
prefix="${1:-${RUNNER_TEMP:-/tmp}/ax360e-ai-lab-vulkan-tools}"
build_root="${AX360E_SHADER_BUILD_ROOT:-${RUNNER_TEMP:-/tmp}/ax360e-ai-lab-shader-build}"
jobs="${AX360E_SHADER_JOBS:-2}"

spirv_tools="$root/app/src/main/cpp/xenia-canary/third_party/SPIRV-Tools"
glslang="$root/app/src/main/cpp/xenia-canary/third_party/glslang"
spirv_headers="$build_root/SPIRV-Headers"
spirv_headers_sha="$(
  sed -n "s/.*'spirv_headers_revision': '\\([^']*\\)'.*/\\1/p" \
    "$spirv_tools/DEPS"
)"

if [[ -z "$spirv_headers_sha" ]]; then
  echo "Could not read the SPIRV-Headers revision from $spirv_tools/DEPS" >&2
  exit 1
fi

mkdir -p "$build_root" "$prefix/bin"
if [[ -d "$spirv_headers/.git" ]]; then
  git -C "$spirv_headers" fetch --quiet origin "$spirv_headers_sha"
  git -C "$spirv_headers" checkout --quiet "$spirv_headers_sha"
else
  git clone --quiet --filter=blob:none --no-checkout \
    https://github.com/KhronosGroup/SPIRV-Headers.git "$spirv_headers"
  git -C "$spirv_headers" checkout --quiet "$spirv_headers_sha"
fi

cmake -S "$spirv_tools" -B "$build_root/spirv-tools" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DSPIRV-Headers_SOURCE_DIR="$spirv_headers" \
  -DSPIRV_SKIP_TESTS=ON \
  -DSPIRV_BUILD_FUZZER=OFF \
  -DSPIRV_BUILD_LIBFUZZER_TARGETS=OFF \
  -DSPIRV_WERROR=OFF
cmake --build "$build_root/spirv-tools" \
  --target spirv-opt spirv-dis --parallel "$jobs"

cmake -S "$glslang" -B "$build_root/glslang" -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DBUILD_EXTERNAL=OFF \
  -DGLSLANG_TESTS=OFF \
  -DENABLE_GLSLANG_BINARIES=ON \
  -DENABLE_HLSL=OFF \
  -DENABLE_OPT=OFF \
  -DENABLE_PCH=OFF
cmake --build "$build_root/glslang" \
  --target glslang-standalone --parallel "$jobs"

install -m 0755 "$build_root/spirv-tools/tools/spirv-opt" \
  "$build_root/spirv-tools/tools/spirv-dis" "$prefix/bin/"
install -m 0755 "$build_root/glslang/StandAlone/glslang" \
  "$prefix/bin/glslangValidator"

"$prefix/bin/glslangValidator" --version >/dev/null
"$prefix/bin/spirv-opt" --help \
  | grep -F -- "--canonicalize-ids" >/dev/null
"$prefix/bin/spirv-dis" --version >/dev/null

echo "$prefix"
