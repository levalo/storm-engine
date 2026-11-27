#!/usr/bin/env python3
import argparse
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import tempfile


RELEASE = "db66022459ffb663aa2b50f6b018bc2e124f5edf"  # MoltenVK v1.4.2
FIX = "1af529ceaa28812e932317f71df2e88c83f58ded"  # KhronosGroup/MoltenVK#2831


def run(*args, cwd=None, **kwargs):
    return subprocess.run(args, cwd=cwd, check=True, **kwargs)


def build_driver(build: Path) -> Path:
    if platform.system() != "Darwin" or platform.machine() != "arm64":
        raise RuntimeError("The local MoltenVK build requires an ARM64 macOS host.")
    # Command Line Tools alone cannot build MoltenVK's Xcode projects.
    run("xcodebuild", "-version")
    build = build.resolve()
    source = build / "_deps" / "moltenvk-src"
    if not source.exists():
        source.parent.mkdir(parents=True, exist_ok=True)
        run("git", "clone", "--no-checkout", "https://github.com/KhronosGroup/MoltenVK.git", str(source))
        run("git", "checkout", "--detach", RELEASE, cwd=source)
    head = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=source, text=True).strip()
    if head != RELEASE:
        raise RuntimeError(f"Unexpected MoltenVK source revision in {source}: {head}")
    print(f"MoltenVK release: {RELEASE}; pool-lifetime fix adapted from: {FIX}", flush=True)
    patch = Path(__file__).with_name("moltenvk-pool-lifetime.patch").read_bytes()
    # Accept only pristine release sources or precisely this already-applied fix.
    reverse = subprocess.run(["git", "apply", "--reverse", "--check"], input=patch,
                             cwd=source, capture_output=True)
    if reverse.returncode:
        if subprocess.check_output(["git", "status", "--porcelain", "--untracked-files=no"], cwd=source):
            raise RuntimeError(f"Refusing to patch modified MoltenVK sources: {source}")
        run("git", "apply", "--check", cwd=source, input=patch)
        run("git", "apply", cwd=source, input=patch)
    else:
        # Compare against a temporary index representing the pinned, patched release.
        with tempfile.TemporaryDirectory() as directory:
            env = os.environ.copy()
            env["GIT_INDEX_FILE"] = str(Path(directory) / "index")
            run("git", "read-tree", RELEASE, cwd=source, env=env)
            run("git", "apply", "--cached", cwd=source, env=env, input=patch)
            changed = subprocess.run(["git", "diff", "--quiet"], cwd=source, env=env)
        if changed.returncode:
            raise RuntimeError(f"Unexpected additional MoltenVK source changes: {source}")

    run("./fetchDependencies", "--macos", cwd=source)
    run("xcodebuild", "build", "-project", "MoltenVKPackaging.xcodeproj",
        "-scheme", "MoltenVK Package (macOS only)", "-destination", "generic/platform=macOS",
        "ARCHS=arm64", "ONLY_ACTIVE_ARCH=YES", "CODE_SIGNING_ALLOWED=NO", cwd=source)
    library = source / "Package/Latest/MoltenVK/dynamic/dylib/macOS/libMoltenVK.dylib"
    if not library.is_file():
        raise RuntimeError(f"MoltenVK build did not produce {library}")
    run("lipo", "-verify_arch", "arm64", str(library))
    destination = build / "moltenvk"
    destination.mkdir(parents=True, exist_ok=True)
    temporary_library = destination / "libMoltenVK.dylib.tmp"
    shutil.copy2(library, temporary_library)
    temporary_library.replace(destination / "libMoltenVK.dylib")
    manifest = destination / "MoltenVK_icd.json"
    temporary_manifest = destination / "MoltenVK_icd.json.tmp"
    temporary_manifest.write_text(json.dumps({
        "file_format_version": "1.0.0",
        "ICD": {"library_path": "./libMoltenVK.dylib", "api_version": "1.4.0",
                "is_portability_driver": True},
    }, indent=2) + "\n")
    temporary_manifest.replace(manifest)
    return manifest


def main() -> None:
    root = Path(__file__).resolve().parents[2]
    parser = argparse.ArgumentParser(description="Build the pinned, pool-lifetime-patched local MoltenVK driver.")
    parser.add_argument("--build-dir", type=Path, default=root / "build/macos-arm64")
    args = parser.parse_args()
    print(f"Local Vulkan driver: {build_driver(args.build_dir)}", flush=True)


if __name__ == "__main__":
    main()
