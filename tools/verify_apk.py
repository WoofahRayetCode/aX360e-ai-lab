#!/usr/bin/env python3

import argparse
import os
import pathlib
import re
import subprocess
import sys
import zipfile


ROOT = pathlib.Path(__file__).resolve().parents[1]
APP_GRADLE = ROOT / "app" / "build.gradle"
BASE_APPLICATION_ID = "io.github.woofahrayetcode.ax360e"
APP_LABEL = "aX360e AI Lab"


def fail(message):
    print(f"ERROR: {message}", file=sys.stderr)
    raise SystemExit(1)


def find_sdk_tool(name):
    configured = os.environ.get(name.upper())
    if configured:
        path = pathlib.Path(configured)
        if path.is_file():
            return path
        fail(f"{name.upper()} does not identify a file: {path}")

    sdk = pathlib.Path(
        os.environ.get("ANDROID_SDK_ROOT") or os.environ.get("ANDROID_HOME") or ""
    )
    if not sdk.is_dir():
        fail("ANDROID_SDK_ROOT or ANDROID_HOME must identify the Android SDK")

    candidates = sorted(
        (sdk / "build-tools").glob(f"*/{name}"),
        key=lambda item: tuple(int(part) for part in re.findall(r"\d+", item.parent.name)),
        reverse=True,
    )
    if not candidates:
        fail(f"{name} was not found under {sdk / 'build-tools'}")
    return candidates[0]


def run(*command):
    result = subprocess.run(command, text=True, capture_output=True)
    if result.returncode:
        fail(
            f"{' '.join(map(str, command))} failed with exit code "
            f"{result.returncode}\n{result.stdout}{result.stderr}"
        )
    return result.stdout + result.stderr


def gradle_value(pattern):
    match = re.search(pattern, APP_GRADLE.read_text(encoding="utf-8"), re.MULTILINE)
    if not match:
        fail(f"Could not find {pattern!r} in {APP_GRADLE}")
    return match.group(1)


def verify_apk(apk, release, require_signed, tag):
    aapt2 = find_sdk_tool("aapt2")
    apksigner = find_sdk_tool("apksigner")
    badging = run(str(aapt2), "dump", "badging", str(apk))

    package = re.search(r"^package: name='([^']+)' versionCode='(\d+)' versionName='([^']+)'", badging, re.MULTILINE)
    if not package:
        fail("Could not parse package metadata")

    package_name, version_code, version_name = package.groups()
    expected_package = BASE_APPLICATION_ID if release else f"{BASE_APPLICATION_ID}.debug"
    expected_version_code = gradle_value(r"^\s*versionCode\s+(\d+)\s*$")
    expected_version_name = gradle_value(r'^\s*versionName\s+"([^"]+)"\s*$')
    if not release:
        expected_version_name += "-debug"

    if package_name != expected_package:
        fail(f"Expected package {expected_package}, found {package_name}")
    if version_code != expected_version_code:
        fail(f"Expected versionCode {expected_version_code}, found {version_code}")
    if version_name != expected_version_name:
        fail(f"Expected versionName {expected_version_name}, found {version_name}")
    if tag and tag != f"v{expected_version_name}":
        fail(f"Tag {tag!r} does not match APK version {expected_version_name!r}")

    label = re.search(r"^application-label:'([^']+)'", badging, re.MULTILINE)
    if not label or label.group(1) != APP_LABEL:
        fail(f"Expected application label {APP_LABEL!r}")

    abis = re.search(r"^native-code: (.+)$", badging, re.MULTILINE)
    if not abis or abis.group(1).strip() != "'arm64-v8a'":
        fail(f"APK is not arm64-v8a-only: {abis.group(1) if abis else 'missing'}")

    forbidden = (b"ca-app-pub-", b"AppOpenAdManager", b"com/google/android/gms/ads")
    with zipfile.ZipFile(apk) as archive:
        dex_files = [name for name in archive.namelist() if re.fullmatch(r"classes\d*\.dex", name)]
        for name in dex_files:
            content = archive.read(name)
            for marker in forbidden:
                if marker in content:
                    fail(f"Found removed ad marker {marker.decode()} in {name}")

    signature_result = subprocess.run(
        (str(apksigner), "verify", "--verbose", "--print-certs", str(apk)),
        text=True,
        capture_output=True,
    )
    verification = signature_result.stdout + signature_result.stderr
    verified = signature_result.returncode == 0 and "Verifies" in verification
    if require_signed and not verified:
        fail(f"Release APK is not validly signed\n{verification}")

    print(f"Package: {package_name}")
    print(f"Version: {version_name} ({version_code})")
    print("ABI: arm64-v8a")
    print(f"Signature: {'verified' if verified else 'unsigned or unverifiable'}")
    for line in verification.splitlines():
        if line.startswith("Signer #1 certificate SHA-256 digest:"):
            print(line)


def main():
    parser = argparse.ArgumentParser(description="Validate an aX360e AI Lab APK")
    parser.add_argument("apk", type=pathlib.Path)
    build_type = parser.add_mutually_exclusive_group(required=True)
    build_type.add_argument("--debug", action="store_true")
    build_type.add_argument("--release", action="store_true")
    parser.add_argument(
        "--allow-unsigned",
        action="store_true",
        help="Permit an unsigned release build for local metadata validation",
    )
    parser.add_argument(
        "--tag",
        help="Require the release tag to be v followed by the Gradle versionName",
    )
    args = parser.parse_args()

    if not args.apk.is_file():
        fail(f"APK does not exist: {args.apk}")
    if args.debug and (args.allow_unsigned or args.tag):
        fail("--allow-unsigned and --tag are valid only with --release")

    verify_apk(
        args.apk,
        release=args.release,
        require_signed=args.release and not args.allow_unsigned,
        tag=args.tag,
    )


if __name__ == "__main__":
    main()
