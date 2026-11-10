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

`MakeShotToFile(path, width, height)` is now implemented and registered with
three script arguments. It queues a backbuffer capture after rendering ends
and before presentation, including a resolve for multisampled backbuffers.
Each zero dimension retains the corresponding screen dimension; `(0, 0)`
therefore saves at full resolution. Positive dimensions resize the image.
Windows path separators are accepted, parent directories are created, and
JPEG (`.jpg`/`.jpeg`), PNG, BMP, and TGA output is supported. Image codecs and
the image resizer are fetched at pinned revisions during configuration.

The return value is `1` when the request is accepted, or `0` for an invalid
request or unavailable device. Since capture is deferred, acceptance does not
guarantee a file was written: capture, resize, and filesystem failures are
reported through the engine log, including the requested filename.
The existing timestamped screenshot hotkey is unchanged.

Raw JPEG texture loading is also implemented on macOS/Linux so the rank
gallery can use the generated images, rather than only writing them.
Original game scripts and the rank-gallery feature have not been disabled.

The session journal is implemented in `ScriptLocationLibrary`:

- `GameLogAdd(string text)` appends an owned copy in chronological order.
  Printable inline color markers `\1`, `\2`, and `\6`, as used by the mod,
  and their corresponding control bytes are removed without changing other
  text or UTF-8 bytes.
- `GameLogGetCount()` returns the entry count.
- `GameLogGetLine(int index)` returns the zero-based entry. Invalid indices
  report an engine diagnostic and fail the script call.
- `GameLogClear()` clears all entries.

History is kept in engine-process memory, outside script/savegame data, so
script-segment unloads and savegame loads do not reset it. It is not written
to disk and starts empty on the next engine launch; there is no rolling cap
that silently discards older entries. Script options still determine which
messages are recorded. Storage tests and a native-engine script check verified
the four functions, marker removal, and retention across segment reloads.

Discord integration has been removed from the supplied game's scripts at the
user's request: the native declaration, presence-update hooks, world-map timer,
implementation, and settings option are gone. No engine-side Discord stub is
used. The changed scripts have also been copied into the existing staged game.
The launcher does not automatically refresh `Program` in an existing stage;
future script changes must likewise be copied there before testing.

The optional `GeoLogMark` diagnostic declaration and location-load call have
also been removed from the original and staged scripts at the user's request.
This removes location markers for geometry-deduplication diagnostics, not
geometry loading or gameplay.

**Current blockers:** the latest startup passes the earlier missing-native
diagnostics and creates a native 1280x720 D3D9 swapchain. It reports expression
compilation errors in `Program/scripts/CompanionTravel.c`, beginning at line
1081 (`No matching ')' in expression`), with further errors at later lines.
The earlier `Incorrect message data` abort was the mod sending
`MSG_SHIP_DO_FAKE_FIRE` as `"ls"` (without the float spread time) and its
`Ship_FakeFire` handler reading a fifth `aref` argument. The original engine read
past the message end silently. `SHIP` now treats the spread time as optional
(default 0) and appends the ship character to the `Ship_FakeFire` event. Message
type mismatches now name the expected type, index and format. Script
`SendMessage` calls now catch them and log them as `RUNTIME ERROR` instead of aborting.
The mod also calls engine natives this engine lacks (for example `clamp`/`Clamp`
in `interface/mainmenu.c`, and `GetShipModelBox`). These log
`Invalid function call` and need investigation.
The supplied mod's shared headers also contain 47 additional numeric
message IDs; the 65 shared numeric IDs compared against the base headers retain
their values. This demonstrates that `target_version = coas` is insufficient
to establish compatibility with the modified Windows engine.

Apart from the explicitly requested Discord and geometry-log marker removals,
no argument checks or gameplay features have been disabled to force startup.
The rank gallery has not yet been reached in the running mod.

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
triangle, checking background/triangle pixels by GPU readback, saving and
decoding a resized JPEG, uploading it as a texture and checking its pixels,
and presenting all 120 frames. When supported, it also checks multisampled
backbuffer capture. CPU screenshot tests cover full-size and resized output,
RGB order, vertical orientation, UTF-8 filenames, and invalid inputs/output
failures. The check explicitly selects DXVK's SDL2 driver to match the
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
