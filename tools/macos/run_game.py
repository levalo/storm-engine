#!/usr/bin/env python3
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess


def select_driver(build: Path, override: Path | None = None) -> Path:
    local = build / "moltenvk" / "MoltenVK_icd.json"
    if override is not None:
        driver = override.resolve()
    elif local.exists():
        driver = local
    else:
        molten = subprocess.check_output(["brew", "--prefix", "molten-vk"], text=True).strip()
        driver = Path(molten) / "etc" / "vulkan" / "icd.d" / "MoltenVK_icd.json"
    if not driver.is_file():
        raise ValueError(f"MoltenVK driver manifest is missing: {driver}")
    library = Path(json.loads(driver.read_text())["ICD"]["library_path"])
    if not library.is_absolute():
        library = driver.parent / library
    if not library.is_file():
        raise ValueError(f"MoltenVK driver library is missing: {library}")
    return driver


def prepare_game(source: Path, build: Path) -> Path:
    source = source.resolve(strict=True)
    build = build.resolve(strict=True)
    stage = build / "game"
    if source == stage or source in stage.parents or stage in source.parents:
        raise ValueError("The original game and staged game directories must not overlap.")

    entries = {entry.name.lower(): entry for entry in source.iterdir()}
    for required in ("engine.ini", "program", "resource"):
        if required not in entries:
            raise ValueError(f"Missing game data: {source / required}")
    marker = stage / ".storm-native-stage.json"
    if stage.exists():
        if not marker.is_file() or json.loads(marker.read_text()) != {"source": str(source)}:
            raise ValueError(f"Refusing to overwrite an unrecognized staging directory: {stage}")
    else:
        # APFS clones share asset data until written; never fall back to copying 28 GB silently.
        subprocess.run(["/bin/cp", "-cR", str(source), str(stage)], check=True)
        ini = stage / entries["engine.ini"].name
        data = ini.read_bytes()
        section = re.search(rb"(?m)^\s*\[", data)
        header, sections = (data[:section.start()], data[section.start():]) if section else (data, b"")
        for key, value in {
            b"Steam": b"0",
            b"full_screen": b"0",
            b"screen_x": b"1280",
            b"screen_y": b"720",
            b"window_borders": b"1",
            b"max_fps": b"60",
        }.items():
            pattern = rb"(?im)^([ \t]*" + key + rb"[ \t]*=[ \t]*)[^\r\n]*"
            header, count = re.subn(pattern, lambda match: match[1] + value, header, count=1)
            if not count:
                header = header.rstrip(b"\r\n") + b"\r\n" + key + b" = " + value + b"\r\n"
        ini.write_bytes(header + sections)
        marker.write_text(json.dumps({"source": str(source)}) + "\n")

    resource = stage / entries["resource"].name
    shared = resource / "shared"
    original_shared = entries["resource"] / "shared"
    if original_shared.is_dir():
        shutil.copytree(original_shared, shared, dirs_exist_ok=True)

    def copy_missing(source_file, destination_file):
        if not Path(destination_file).exists():
            shutil.copy2(source_file, destination_file)
        return destination_file

    shutil.copytree(build / "Release" / "resource" / "shared", shared,
                    dirs_exist_ok=True, copy_function=copy_missing)
    shutil.copytree(build / "Release" / "resource" / "techniques", resource / "techniques", dirs_exist_ok=True)
    return stage


def main() -> None:
    root = Path(__file__).resolve().parents[2]
    parser = argparse.ArgumentParser(description="Stage and run the experimental native ARM64 Storm engine.")
    parser.add_argument("--game-dir", type=Path, default=root / "Corsairs_Ship_Pack")
    parser.add_argument("--build-dir", type=Path, default=root / "build" / "macos-arm64")
    parser.add_argument("--prepare-only", action="store_true")
    parser.add_argument("--vulkan-driver", type=Path, help="Override the local/Homebrew Vulkan driver manifest.")
    args = parser.parse_args()

    build = args.build_dir.resolve(strict=True)
    engine = build / "Release" / "engine"
    if not engine.is_file():
        parser.error(f"Build the native engine first: {engine}")
    stage = prepare_game(args.game_dir, build)
    native_engine = stage / "engine-native"
    shutil.copy2(engine, native_engine)
    print(f"Native game directory: {stage}", flush=True)
    if args.prepare_only:
        return

    prefix = subprocess.check_output(["brew", "--prefix"], text=True).strip()
    driver = select_driver(build, args.vulkan_driver)
    print(f"Vulkan driver: {driver}", flush=True)
    env = os.environ.copy()
    env["DYLD_LIBRARY_PATH"] = os.pathsep.join(filter(None, (str(Path(prefix) / "lib"),
                                                          env.get("DYLD_LIBRARY_PATH"))))
    env["VK_DRIVER_FILES"] = str(driver)
    os.chdir(stage)
    os.execve(native_engine, [str(native_engine)], env)


if __name__ == "__main__":
    main()
