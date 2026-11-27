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

### MoltenVK completion-thread crash

A crash in `MVKMTLBufferAllocationPool::returnAllocation` with
`mutex lock failed: Invalid argument` matches an upstream temporary-buffer
pool lifetime issue. [KhronosGroup/MoltenVK#2831](https://github.com/KhronosGroup/MoltenVK/pull/2831)
retains the pool until outstanding Metal completion callbacks return their
allocations. The fix is unmerged; the local build is experimental and does not
replace or modify the Homebrew driver.

To build MoltenVK 1.4.2 with that pinned fix, install full Xcode (Command Line
Tools alone are insufficient), select its developer directory, and run:

```sh
DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer \
  python3 -B tools/macos/build_moltenvk.py
python3 -B tools/macos/run_game.py
```

The build script pins the release and carries a minimal backport of fix commit
`1af529ceaa28812e932317f71df2e88c83f58ded`, uses MoltenVK's pinned
dependency fetcher, and publishes the local driver manifest only after a
successful ARM64 build. The launcher prefers
`build/macos-arm64/moltenvk/MoltenVK_icd.json` when present, otherwise it uses
Homebrew. It prints the selected manifest. Use `--vulkan-driver /path/to/manifest.json`
to select a driver explicitly. Missing libraries in a selected manifest are
errors, not silent fallbacks.

The local driver has not yet been built or GPU-validated on the current host,
which has only Command Line Tools. After building, validate it with the graphics
smoke test using `VK_DRIVER_FILES` set to the printed local manifest, then
retry gameplay. A successful build alone does not prove the intermittent crash
is resolved.

#### Build on GitHub instead of installing Xcode locally

The manually triggered [Build patched MoltenVK workflow](../.github/workflows/build_moltenvk.yml)
uses a GitHub-hosted ARM64 macOS 15 runner with Xcode. It builds only the
open-source driver; it does not need the game data or licensed FMOD SDK.

1. Push the workflow, driver build script, patch, launcher, and Python tests
   to GitHub. A new manually triggered workflow must be present on the default
   branch before its **Run workflow** button is available.
2. Open **Actions → Build patched MoltenVK → Run workflow** and select the
   branch containing those changes. Runner availability and Actions billing
   depend on the repository's plan.
3. After a successful run, download the
   **moltenvk-pool-lifetime-macos-arm64** artifact from that run's summary.
   Artifacts expire after 14 days.
4. Extract its contents into `build/macos-arm64/moltenvk/` so that
   `MoltenVK_icd.json` and `libMoltenVK.dylib` are directly inside that directory.
5. Restart using `python3 -B tools/macos/run_game.py`. Confirm that its printed
   manifest path points to the local driver, then repeat the same fort battle.

No local Xcode installation or engine rebuild is needed to use the artifact.
Keep the manifest and library together: the manifest uses a relative library
path. Remove or move that local driver directory to return to Homebrew.
The workflow has not yet been executed; a successful CI build still requires
GPU and gameplay validation locally.

If an older workflow fails with `lipo: unknown architecture specification flag`
followed by the library path, update to the corrected build script and start
a new **Run workflow** on that branch. The old command placed the input file
after `-verify_arch`, which expects a list of architectures. Re-running the
old failed run uses its original revision, not the corrected script.

Disabling fort cannon muzzle smoke did not prevent the same completion-thread
crash, so that experiment was removed and normal smoke restored in both the
source and the existing staged game. Existing stages do not automatically
refresh scripts from the source directory.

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
| Corsairs_Ship_Pack | Gameplay reached; controls list, scrolling and key remapping verified manually |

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

Entity ID generations survive `DeleteEntities()` when starting a new game or
loading a save. Stale script object references must not become valid for
unrelated replacement entities; otherwise weather creation can be skipped and
SunGlow initialization aborts with `No found WEATHER entity!`. Core regression
tests cover invalidating stale references across a full entity reset.

Ship model previews, including SailsGerald and the encyclopedia, use
`MSG_SHIP_SET_CHAR` to associate a character without mounting a full ship.
The ship module handles that message before the preview's sails are created.

Deck-view cannon firing supports the mod's hold/release control: aim through
a loaded broadside, hold the mapped `Ship_Fire` key, then release to fire.
This uses the current key binding, not a hard-coded Space or mouse button.
Scripts that already fire on press do not fire again on release. Leaving deck
view, pausing, or losing the control cancels a pending shot. The existing
target-relation event still handles firing at friendly or neutral ships.
Third-person fire retains automatic enemy targeting; it does not fire into
empty water or at friendly ships. Regression tests cover the input lifecycle;
the complete friendly-target shot still requires in-game verification.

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

Raw (non-`.tx`) texture loading is implemented on macOS/Linux. It is used when
`<name>.tx` is missing but `<name>` exists. DDS files with DXT1/DXT3/DXT5,
A8R8G8B8/X8R8G8B8, R5G6B5, A1R5G5B5/X1R5G5B5 and A4R4G4B4 data are uploaded
with all their mip levels. 24-bit RGB DDS is expanded to X8R8G8B8. JPEG, PNG,
TGA and BMP are decoded to A8R8G8B8. Cube and volume DDS textures are not
supported. The loader also lets the rank gallery use the generated images,
rather than only writing them.
Original game scripts and the rank-gallery feature have not been disabled.

The mod's `RIBBON` interface node is implemented natively, using the existing
table cell renderer and script data format rather than replacing it with a
`TABLE` alias. It supports:

- Continuous, eased mouse-wheel scrolling under the pointer, without changing
  the selected row; keyboard navigation keeps selection visible.
- Scrollbar dragging and buttons, with positions mapped to the content range.
- Fixed headers, variable row heights, cell images, column selection, and the
  existing table update, hit-test, click, selection and activation commands.
- Hidden zero-height headers, as used by the shipyard tuning lists; body rows
  retain positive heights for scrolling and hit testing.
- GPU scissor clipping of partial rows, scaled to the current viewport.
- Script `top`/`select` attributes and the `RibbonTopChange(node, top)` event.
- Repeated `slotnodes` groups: save thumbnails, captions and achievement bars
  move with the partially visible rows and share their rendering/input clip.
- Repeated `rownodes = #height,node,...` groups, used by Graphics settings:
  existing sliders, labels and buttons form a scrollable container without
  script table rows. Heights include empty spacer rows; controls retain their
  within-row offsets and share the container's drawing and input clip.
  Wheel/trackpad input, scrollbar dragging and scrollbar step commands use the
  full content range instead of treating this mode as an empty table.

Controls tabs, key symbols, scrolling and key reassignment were verified in
the native game. Automated tests cover scroll bounds, fractional positions,
hit testing, fixed headers, changing data and slot-node movement. A separate
native GPU check verifies clipped pixels and restoration of nested scissor
state. These checks do not establish that every mod interface is fully
compatible.

The third-person ship camera only updates the view during its execute stage.
Its old debug sphere and translucent camera-collision ellipsoid are not rendered:
the mod schedules the camera in both sea and interface render layers, which
previously made these overlays cover the ship and tint the scene. The camera's
movement and collision calculations are unchanged.

Attribute tree moves now repair each direct child's parent link. This also
fixes nested `CopyAttributes` calls used by global-map encounter generation:
previously descendants could retain parent pointers to destroyed temporary
copies, crashing `WorldMap::AttributeChanged` when it walked their ancestry.
The destination subtree keeps its name and parent, and descendant addresses
remain stable. Core and world-map tests exercise copied encounter data after
the source has been destroyed.

The mod's sea initialization also requires the `SPRITE_FX` entity. It is now
registered natively, with `MSG_SPRITEFX_PLAY = 30173` (`"lsffff"`: effect name,
world X/Y/Z, scale), so creating it no longer throws `invalid entity name`.
Unknown-entity exceptions now include the requested class name.

`SPRITE_FX` reads `RESOURCE/INI/sprite_fx.ini` on creation and supports:

- Single or multiple textures, row-major atlas frames, frame timing, looping,
  delayed starts, fade-in and fade-out (a default 30% tail for one-shot effects).
- Camera-facing billboards and horizontal world-space quads, random size and
  angle, world offsets, tint, and scale (`0` or `1` preserves the base size).
- Nested composite layers with cumulative offsets/delays, up to eight levels.
  Missing layers, cycles and invalid values are reported rather than ignored.
- The six `sprite_fx_add`, `sprite_fx_alpha`, `sprite_fx_glow` techniques and
  their `_top` variants. Effects never write depth; `_top` bypasses depth tests.
  Glow adds a brightness-based pass to the alpha-blended image.

Textures are loaded on first playback and released when the sea entity is
deleted. A failed effect request returns `0` and logs the effect name and
reason; successful requests return `1`. No game scripts or effects are disabled.
The supplied hull-hit and shockwave atlases were exercised in a 120-frame native
engine run. The supplied `glow_white` definition references
`effects/exp_glow_white.dds`, which is absent from the provided assets; attempting
to play it reports a missing-texture diagnostic rather than fabricating a
replacement. Full sea gameplay still requires manual validation.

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

**Current status:** the mod reaches gameplay after character selection, confirmed
in a manual test of the rebuilt native engine. Script-side runtime errors remain,
including `Addons/Arena.c` reading `PChar.skill.*` before a character exists.
Earlier blockers that were fixed in the engine:

- Character-selection freeze: formatted text containing a color-only line or
  trailing color tag could leave the input pointer unchanged. The formatter
  repeatedly allocated the same line, consuming a CPU core and growing to
  16 GB in the captured reproduction. It now consumes these tags, preserves
  word wrapping, and respects raw-buffer and UTF-8 boundaries. Regression
  tests cover tags, narrow lines, explicit blank lines, and buffer boundaries.
- `Incorrect message data` abort. The mod sends `MSG_SHIP_DO_FAKE_FIRE` as
  `"ls"` (without the float spread time), and its `Ship_FakeFire` handler reads
  a fifth `aref` argument; the original engine read past the message end
  silently. `SHIP` now treats the spread time as optional (default 0) and
  appends the ship character to the `Ship_FakeFire` event.
- Message type mismatches now name the expected type, index and format.
  Script `SendMessage` calls catch them and log them as `RUNTIME ERROR`
  instead of aborting.
- The script compiler now accepts `&&`/`||` inside parentheses, for example
  `if (a && (b || c))`, as used in `scripts/CompanionTravel.c`.

Natives that the mod's engine provides and this engine now implements:

- `Clamp(int value, int min, int max)` (script library).
- `GetSailSpeed(holeQ, holeMax, maxSpeed, holeDepend)` (rigging library).
- `GetShipModelBox(string model, int axis)` (rigging library). It loads
  `RESOURCE/MODELS/<model>` into a temporary model with texture loading
  disabled. It returns the X/Y/Z size of the union of all node boxes, like
  `SHIP::CalcRealBoxsize`, and caches the result per model. Unknown models
  return 0.
- `ApplyVideoMode(w, h, fullScreen, msaa, vsync)` only writes `engine.ini`;
  the change applies on the next start.
- `SetFpsOptions(show, maxFps)` applies immediately and writes
  `show_fps`/`max_fps`. The main loop reads the cap through
  `Core::GetMaxFps()`.
- `SetProgressAnimation(texture)` writes `[ProgressImage] Texture` and is used
  from the next loading screen. If the configured texture is missing, the
  engine falls back to `Loading\progress.tga`.
- `SetInterfaceTheme(blue)` writes `[Interface] BlueTheme`. While it is
  enabled, textures under `interfaces\` are replaced by a `<name>_blue<ext>`
  sibling when one exists. This affects interfaces opened after the switch.
- `SetLetterbox` writes `[Interface] Letterbox`. `SetRetainMB` and
  `SetGeometryRetainMB` write `[Texture]`/`[Geometry] RetainMB`. `SetWarmAssets`
  and `SetWarmTexturesMB` write `[Cache]`. `SetLargeBackBuffer` writes
  `UseLargeBackBuffer`, `SetPinTextures` writes `[Sky] PinTextures`, and
  `SetScriptCache` writes `[script] cache_mode`. `SetShadowMode` writes
  `[Shadow] Enable`, and `SetFlareMode` writes `[Ship] FlareMode`. These only
  persist the value; this engine has no letterbox canvas, texture or geometry
  retain caches, asset warming, sky pinning, shadow modes or flare modes yet.

At startup the renderer publishes the values the options menu reads on the
script `Render` object:

- `videoW`, `videoH`, `videoFull`, `videoMsaa`, `videoVsync`, `msaa`, `vsync`
- `show_fps`, `max_fps`, `letterbox`, `blueTheme`, `retainMB`, `geoRetainMB`,
  `progressAnim`
- `warmAssets`, `warmTexturesMB`, `pinTextures`, `scriptCacheMode`,
  `shadowMode`, `flareMode`, `largeBackBuffer`, each with a `*Boot` snapshot

The setters keep these attributes current.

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
./build/macos-arm64/Release/sprite_fx-test
./build/macos-arm64/Release/sea_cameras-test
./build/macos-arm64/Release/worldmap-test
python3 -B -m unittest discover -s tools/macos -p 'test_*.py' -v
```

The ribbon GPU test is hidden from the default interface suite because it
requires a graphical session. Run it explicitly:

```sh
DYLD_LIBRARY_PATH="$(brew --prefix)/lib" \
  VK_DRIVER_FILES="$(brew --prefix molten-vk)/etc/vulkan/icd.d/MoltenVK_icd.json" \
  ./build/macos-arm64/Release/xinterface-test '[.ribbon-gpu]'
```

With the staged game assets available, validate the actual Graphics settings
layout (including its child control positions and full scroll range):

```sh
STORM_GRAPHICS_SETTINGS_INI="$PWD/build/macos-arm64/game/RESOURCE/INI/interfaces/option_screen.ini" \
  ./build/macos-arm64/Release/xinterface-test '[.graphics-settings]'
```

The sprite GPU test checks both atlas cells, alpha/additive/glow blending,
depth occlusion, all six techniques and restoration of rendering state using
pixel readback:

```sh
DYLD_LIBRARY_PATH="$(brew --prefix)/lib" \
  VK_DRIVER_FILES="$(brew --prefix molten-vk)/etc/vulkan/icd.d/MoltenVK_icd.json" \
  ./build/macos-arm64/Release/sprite_fx-test '[.sprite-fx-gpu]'
```

## Remaining validation

- Obtain the source matching the mod's engine and resolve its API requirements.
- Build and test on the requested M2 Pro/macOS 15 target.
- Exercise Storm's real shaders, textures, depth buffers, and device resets.
- Validate audio/video, input, land/sea gameplay, combat, and save/load.
- Add relocatable app packaging and native macOS CI.
