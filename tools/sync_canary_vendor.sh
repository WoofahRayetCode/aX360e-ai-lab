#!/usr/bin/env bash

set -euo pipefail

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
check_only=false
if [[ "${1:-}" == "--check" ]]; then
  check_only=true
  shift
fi

canary_ref="${1:-b18fd867d33a3045a7611fc222a9baca85982454}"
patch_path="${2:-$root/patches/canary-android-b18fd867.patch}"
edge_patch_path="${3:-$root/patches/xenia-edge-selected.patch}"
vendor_dir="$root/app/src/main/cpp/xenia-canary"

if [[ ! "$canary_ref" =~ ^[0-9a-f]{40}$ ]]; then
  echo "Canary ref must be a full 40-character commit ID" >&2
  exit 1
fi
patch_path="$(realpath "$patch_path")"
edge_patch_path="$(realpath "$edge_patch_path")"
if [[ ! -f "$patch_path" ]]; then
  echo "Patch does not exist: $patch_path" >&2
  exit 1
fi
if [[ ! -f "$edge_patch_path" ]]; then
  echo "Edge patch does not exist: $edge_patch_path" >&2
  exit 1
fi

cache_root="${AX360E_CANARY_CACHE:-${XDG_CACHE_HOME:-$HOME/.cache}/ax360e-ai-lab}"
source_dir="$cache_root/canary-${canary_ref:0:12}"
vendor_relative="app/src/main/cpp/xenia-canary"
mkdir -p "$cache_root"

if [[ ! -d "$source_dir/.git" ]]; then
  git init --quiet "$source_dir"
  git -C "$source_dir" remote add origin \
    https://github.com/xenia-canary/xenia-canary.git
fi

patch_applied=false
temporary_canary_apply=false
trap 'if "$temporary_canary_apply"; then git -C "$source_dir" apply --reverse "$patch_path"; fi' EXIT
if [[ "$(git -C "$source_dir" rev-parse --verify HEAD 2>/dev/null || true)" \
      == "$canary_ref" ]] &&
   git -C "$source_dir" apply --reverse --check "$patch_path" \
      >/dev/null 2>&1; then
  patch_applied=true
else
  if [[ -n "$(git -C "$source_dir" status --porcelain 2>/dev/null || true)" ]]; then
    echo "Refusing to reuse a dirty Canary cache: $source_dir" >&2
    exit 1
  fi
  git -C "$source_dir" fetch --quiet --depth 1 origin "$canary_ref"
  git -C "$source_dir" checkout --quiet --detach FETCH_HEAD
  git -C "$source_dir" submodule sync --recursive
  git -C "$source_dir" submodule update --init --recursive --depth 1
fi

if [[ "$(git -C "$source_dir" rev-parse HEAD)" != "$canary_ref" ]]; then
  echo "Canary checkout did not resolve to the requested commit" >&2
  exit 1
fi

if "$patch_applied"; then
  echo "Patch is already applied to $canary_ref"
else
  git -C "$source_dir" apply --check "$patch_path"
  git -C "$source_dir" apply "$patch_path"
  if "$check_only"; then
    temporary_canary_apply=true
  fi
fi

if git -C "$source_dir" apply --reverse --check "$edge_patch_path" \
    >/dev/null 2>&1; then
  echo "Selected Edge patch is already applied to $canary_ref"
else
  git -C "$source_dir" apply --check "$edge_patch_path"
  if "$check_only"; then
    echo "Canary and Edge patch checks passed for $canary_ref"
    exit 0
  fi
  git -C "$source_dir" apply "$edge_patch_path"
fi

if "$check_only"; then
  echo "Canary and Edge patches are reproducible for $canary_ref"
  exit 0
fi

if ! git -C "$root" diff --quiet -- "$vendor_relative" ||
   ! git -C "$root" diff --cached --quiet -- "$vendor_relative" ||
   [[ -n "$(git -C "$root" ls-files --others --exclude-standard -- \
       "$vendor_relative")" ]]; then
  echo "Refusing to replace a dirty Canary vendor directory" >&2
  exit 1
fi

rsync -a --delete --exclude='.git' "$source_dir/" "$vendor_dir/"
echo "Synced Xenia Canary $canary_ref into $vendor_dir"
