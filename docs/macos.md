# Native macOS / Apple Silicon port

## Status

The native base engine builds and starts on Apple Silicon. This is an
experimental port, not a playable Corsairs_Ship_Pack release. The Windows and
Linux builds retain their existing Conan dependencies. macOS uses CMake
FetchContent for the open-source dependencies, system SDL2/zlib, and a
user-supplied licensed FMOD SDK. Crash reporting and Steam integration are not
supported in this experimental configuration. Sentry has no backend or network
transport; C++ allocations still use mimalloc without macOS-wide malloc
interposition.

Verification was performed on the execution host, which reports an Apple M4 Pro
and macOS 26.6.2, not the requested M2 Pro/macOS 15 combination. The current build
uses the host toolchain's default deployment target. Deployment to macOS 15,
including the minimum versions required by the external libraries, remains
unverified; do not assume binaries built on the verification host will run there.

| Check | Result |
| --- | --- |
| Full engine | Built as a Mach-O ARM64 executable |
| SIMD math/sea helpers | 141 assertions in 6 cases passed on ARM64 and x86 |
| Apple module retention | Static registration test passed on ARM64 and x86 |
| Core message ABI | 12 assertions in 2 cases passed |
| Existing utilities | 58 assertions in 4 cases passed |
| Existing interface parser | 20 assertions in 2 cases passed |
| Game staging | 3 Python tests passed |
| Native D3D9 | Triangle pixels verified by readback; 120 frames presented |
| Corsairs_Ship_Pack | Engine starts; script compilation blocked by API mismatch |

The engine's SSE math and sea-normal helpers use sse2neon on ARM64 and retain
native SSE on x86. Regression tests exercise rounding, invalid float conversions,
SIMD lane order, sea normals, and matrix blending.
An Apple linker regression test also verifies that a module with only a static
registration constructor is retained in the executable.

The experimental graphics check uses the macOS DXVK fork at
`generalsx-project/dxvk`, pinned to
`870371520577d3781690f167ec33c45a0f17fd43`. This is separate from the existing
Linux DXVK revision. It tests a native D3D9 device through Vulkan/MoltenVK;
it does not prove compatibility with Storm's full renderer or the game.

## Build the native engine

Install the Xcode command line tools and use an ARM64 shell. Provide a trusted,
licensed macOS FMOD Core 2.02 SDK containing an ARM64/universal library:

```text
FMOD/api/core/inc/fmod.hpp
FMOD/api/core/lib/libfmod.dylib
```

The supplied FMOD 2.02.35 SDK builds successfully. The SDK and game assets are
excluded from Git; neither is redistributed with the port.

From the repository root:

```sh
brew bundle install --no-upgrade --file tools/macos/Brewfile
cmake --preset macos-arm64
cmake --build --preset macos-arm64
```

For an SDK outside the repository, pass
`-DSTORM_FMOD_ROOT=/absolute/path/to/FMOD` when configuring. The native executable
is `build/macos-arm64/Release/engine`. Runtime headers/techniques and a copy of
the FMOD library are deployed beside it. This is a development build with
build-tree library paths, not a relocatable app bundle.

macOS may require approval for a downloaded FMOD SDK through System Settings >
Privacy & Security. The launcher does not remove quarantine, re-sign third-party
libraries, or disable Gatekeeper.

## Stage and attempt to launch the game

```sh
python3 -B tools/macos/run_game.py --prepare-only
python3 -B tools/macos/run_game.py
```

The default source is `Corsairs_Ship_Pack`; override it with
`--game-dir /absolute/path/to/game`. `--build-dir` selects a different Release
build directory.

The launcher creates an APFS copy-on-write clone under
`build/macos-arm64/game`, preserving the original game. It initializes only the
clone's configuration to windowed 1280x720, 60 FPS, Steam disabled, and visible
window borders. Subsequent runs preserve the staged settings.

The clone retains the mod's shared script headers; missing base headers are
added without replacing mod definitions. Matching base-engine techniques are
overlaid. A native executable is copied into the staged game so the compiler
loads shared headers relative to that executable, rather than from the base
build's deployment directory. Keep the build directory in place: the copied
executable still uses its build-tree library paths.

Logs and saves use the engine's SDL preference directory, normally
`~/Library/Application Support/Akella/Sea Dogs`. Consult `Logs/error.log` for
script compilation diagnostics.

**Current blocker:** the mod calls `MakeShotToFile(path, width, height)` in
`Program/scripts/FinalGame.c:66`. The mod declares this native function in
`Program/seadogs.c:106`, but this engine does not implement or register it.
The compiler's `args:0` diagnostic does not indicate a working zero-argument
implementation. The existing renderer screenshot file writer is Windows-only
and uses timestamped screenshot paths, so replacing the call would not preserve
the mod's per-profile rank images. Preserving this feature requires an engine
implementation with macOS image encoding and the requested output path.
The supplied mod's shared headers also contain 47 additional numeric
message IDs; the 65 shared numeric IDs compared against the base headers retain
their values. This demonstrates that `target_version = coas` is insufficient
to establish compatibility with the modified Windows engine.

Startup currently fails with `fail to create program` after reporting the
`MakeShotToFile` argument mismatch. No argument checks or game features have
been disabled to force startup. Work is paused at the verified native base
engine; the next step is obtaining the matching modified engine source or
undertaking a separate, explicitly scoped compatibility effort.

## Build and run the checks

Use an ARM64 shell and the Xcode command line tools. From the repository root:

```sh
brew bundle install --no-upgrade --file tools/macos/Brewfile
cmake --preset macos-arm64-checks
cmake --build --preset macos-arm64-checks
ctest --preset macos-arm64-checks
```

The graphics check is deliberately not an automated CTest test: it requires a
logged-in graphical macOS session and opens a window. Run it explicitly:

```sh
DYLD_LIBRARY_PATH="$(brew --prefix)/lib" \
  VK_DRIVER_FILES="$(brew --prefix molten-vk)/etc/vulkan/icd.d/MoltenVK_icd.json" \
  ./build/macos-arm64-checks/tests/portability/storm-d3d9-smoke
```

Success requires creating a D3D9 hardware device, drawing a fixed-function
triangle, checking background/triangle pixels by GPU readback, and presenting
all 120 frames. The check explicitly selects DXVK's SDL2 driver to match the
engine, even if SDL3 is also installed.
Missing Vulkan support, device creation errors, presentation errors, and closing
the window early are failures, not skipped checks. Inspect the DXVK log if
device creation fails.

To run only CPU portability checks without SDL, Vulkan, or Meson:

```sh
cmake -S . -B build/arm64-portability -G Ninja \
  -DSTORM_PORTABILITY_TESTS_ONLY=ON \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_BUILD_TYPE=Release
cmake --build build/arm64-portability
ctest --test-dir build/arm64-portability --output-on-failure
```

The CPU checks can also run on an x86 host; omit the macOS architecture setting.
Dependencies are fetched into the build directory at pinned revisions.

The full build runs its core, utility, and interface tests after linking them.
They can also be repeated directly:

```sh
./build/macos-arm64/Release/core-test
./build/macos-arm64/Release/util-test
./build/macos-arm64/Release/xinterface-test
python3 -B -m unittest discover -s tools/macos -p 'test_*.py' -v
```

## Remaining validation

- Obtain the source matching the mod's engine and resolve its API requirements.
- Build and test on the requested M2 Pro/macOS 15 target.
- Exercise Storm's real shaders, textures, depth buffers, and device resets.
- Validate audio/video, input, land/sea gameplay, combat, and save/load.
- Add relocatable app packaging and native macOS CI.
