# OpenMinotaur

![The Minotaur Project — Llamasoft iOS Archives](docs/images/title-banner.png)

OpenMinotaur is a free, open-source preservation and documentation project supporting
the nine titles released by Llamasoft for iOS and subsequently de-listed. This project
aims to lift the burden of ongoing support for these titles by reconstructing them as
native C++ source that can be easily adapted to a wide range of target platforms, and
to support them with a premium presentation and feature set through the optional iOX
launcher.

The original games and their assets are copyright Llamasoft Ltd, 2011-2013 and are
included here with explicit permission from the author. The project's software license
applies to this project's original features, and does not imply broader permission on
behalf of the original author.

There are three main components of OpenMinotaur:

### Games

The Minotaur Project consisted of nine original titles:

- Minotaur Rescue
- Minotron 2112
- Deflex
- Goat Up
- Caverns of Minos
- Gridrunner
- Five a Day
- Super Ox Wars
- Goat Up 2

[![Gameplay from all nine original Minotaur Project games in their native aspect ratios](docs/images/nine-games.png)](docs/images/nine-games.png)

These games were reconstructed in native C++ from the original iOS releases,
with Android ports consulted where they helped identify missing function names.
They use SDL3 for platform-independent input and output. Native controller
support tuned for each game replaces the obsolete iCade controller path.
Menus have been adapted so everything is navigable by
controller or touch, and the port addresses a number of bugs. Fidelity to the
original games remains the goal.

### iOX Launcher Experience

While standalone builds are supported, the recommended way to enjoy OpenMinotaur is
through iOX, a polished, feature-rich compilation experience that includes all nine
games and an attractive GUI to explore them. iOX features:

- Nostalgic retro-mobile interface
- Skeuomorphism! Live the world Jony Ive dreamed for us.
- Display settings including resolution and orientation
- Screen filters for low-res, CRT, and Scanlines
- LiveSynth Bezels: Custom light synths that respond to your gameplay.
- LiveWidgets: Bezel overlays with live gameplay stats in all nine titles.
- Infostand with instructions for each game, disguised as retro-magazine parodies.

The iOX interface pays homage to the skeuomorphic design of the early 2010s, a cheeky
parody that runs on a fictional Minorola device. It features smooth animations and
transitions, an "app" for tracking achievements, settings menus, and informational
screens. Menu sounds shift to harmonize with the ambient music patterns.

<p>
  <a href="docs/images/iox-home.png"><img src="docs/images/iox-home.png" width="32%" alt="iOX home screen with all nine games and the app dock"></a>
  <a href="docs/images/iox-achievements.png"><img src="docs/images/iox-achievements.png" width="32%" alt="The iOX Achievements app showing the Minotaur Rescue checklist"></a>
  <a href="docs/images/iox-infostand.png"><img src="docs/images/iox-infostand.png" width="32%" alt="The iOX Infostand with illustrated game guides on a bookshelf"></a>
</p>

The LiveSynth feature makes use of a light synth engine adapted, in part, from shaders
used in Neon Engine titles from around the same time. Each game has a custom scene
authored in NHML and driven by gameplay hooks. LiveSynth can also pull from the game's
framebuffer and audio output.

LiveWidgets are designed to help score-attack players better track and understand their
gameplay. They expose hidden scoring mechanics, track power-ups and effect cooldowns
and progress toward achievements. They are principally vector objects, drawn with our
own vector beam simulation, and cached to raster at runtime for performance reasons.
Widgets are stored using WidgetML for responsive placement and clear semantics.

[![Gridrunner in 16:9 with a LiveSynth bezel and LiveWidgets showing gameplay stats](docs/images/gridrunner-livesynth-livewidgets.png)](docs/images/gridrunner-livesynth-livewidgets.png)

### Development

A long-term goal for the project is to support not only the porting and playing of
these games, but understanding and further development. OpenMinotaur unifies these
titles under a shared reconstruction of the Neon Engine, with games as individual
modules. It is my hope that, after launch, I can work toward
building an SDK to support further development of games with this engine.

In addition, I will be sharing tools used in the creation of LiveSynth and
LiveWidgets for any developers who wish to use these features in their own projects.

Version 1.0 includes the nine Infostand
guides and supports suspending an active run across app restarts.
See the [release notes](RELEASE-NOTES.md) for changes in 1.0.1 and earlier versions.

## Build

Install CMake 3.20+, Python 3.10+ and a C++17 compiler. Supply SDL3 through an
installed CMake package, a source checkout at `third_party/SDL3`, or
`-DSDL3_SOURCE_DIR=/path/to/SDL3`.

Windows with Visual Studio:

```sh
cmake -S . -B build -DSDL3_SOURCE_DIR=/path/to/SDL3
cmake --build build --config Release
```

Run `build/Release/minotaur.exe`. CMake copies the SDL3 shared library beside
the executable when SDL is built from source.

Linux or macOS with Ninja:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DSDL3_SOURCE_DIR=/path/to/SDL3
cmake --build build
./build/minotaur
```

### Automated release packages

The **Release packages** workflow builds an Android ARM64 debug APK and desktop
packages on pushes to `main` and `patch/**`. Desktop outputs include separate full
collection and standalone archives for Windows x64, Linux x64 and ARM64, and
Apple silicon and Intel Macs.

### iOS preview

The collection targets iOS and iPadOS 16 or newer and uses SDL's UIKit OpenGL ES 3
context. The **iOS preview builds** workflow builds an unsigned ARM64 device bundle
and an Apple silicon Simulator bundle. It runs the launcher and Five a Day in
an iPhone Simulator and saves screenshots with the Simulator artifact.

On an Apple silicon Mac with Xcode, CMake and Python 3, build the Simulator app with
the same SDL release as Android.

```sh
git clone --depth 1 --branch release-3.2.24 https://github.com/libsdl-org/SDL.git _deps/SDL
cmake -S . -B build-ios-sim -G Xcode \
  -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphonesimulator \
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=16.0 \
  -DSDL3_SOURCE_DIR="$PWD/_deps/SDL" -DSDL_STATIC=ON -DSDL_SHARED=OFF \
  -DBUILD_TESTING=OFF
cmake --build build-ios-sim --config Release --target minotaur
```

For a connected iPhone or iPad, configure a separate build directory with
`-DCMAKE_OSX_SYSROOT=iphoneos`. Set `-DMINO_IOS_BUNDLE_ID` to an identifier your
Apple team can sign, then open the generated Xcode project and select your team
and device to run `minotaur`.

### Patch releases

For a patch release, update the version in `CMakeLists.txt` and
`platform/build_info.h`, increment Android's `versionCode` and update its
`versionName` in `android/app/build.gradle`, then add a matching
`# Version X.Y.Z` section to `RELEASE-NOTES.md`. Push a matching tag such as
`v1.0.1`. After all builds pass, GitHub creates a draft with the signed Android
collection APK and standalone archive, desktop archives, and one SHA-256
manifest. Review the draft before publishing it.

The tag-only `android-release` environment holds the
`OPENMINOTAUR_ANDROID_SIGNING` secret. It is the release signing settings JSON
described below with `storeBase64` containing the base64-encoded keystore in place
of `storeFile`. The workflow verifies each release APK against the project's
published signing certificate.

#### Local Linux and macOS packages

The local packaging script builds the full iOX
collection and a separate archive of all ten standalone executables, including
Gridrunner Classic. It uses the pinned SDL3 source and embeds both SDL3 and the
game assets. Each archive is accompanied by a SHA-256 checksum.

- **Linux x86-64 and ARM64** release builds use Ubuntu 24.04. Extract
  the `.tar.gz` and run `./minotaur` for the collection or run the game by its
  executable name from the standalone archive. The games need a desktop with
  OpenGL 3.3 support.
- **macOS 13 or later** has separate Apple silicon (`arm64`) and Intel (`x64`)
  ZIPs. Extract the archive and open the desired `.app` in Finder. Local builds
  use ad-hoc signatures for testing. Distribution with standard
  Gatekeeper approval requires Developer ID signing and Apple notarization.

On the target platform, install Ninja and the compiler and Python requirements
above. On macOS use Apple's Command Line Tools. On Ubuntu install the desktop
development libraries and virtual display used by the packaging checks.

```sh
sudo apt-get install build-essential cmake ninja-build python3 libasound2-dev \
  libpulse-dev libudev-dev libx11-dev libxext-dev libxrandr-dev libxcursor-dev \
  libxi-dev libxfixes-dev libxss-dev libwayland-dev libxkbcommon-dev \
  libgl1-mesa-dev libegl1-mesa-dev libgl1-mesa-dri xvfb xauth
```

Use an SDL 3.2.0 source checkout and run the following on each target host.
The script tests the builds and writes the archives under
`build-release-archives/`.

```sh
bash tools/package_desktop.sh /path/to/SDL
```

### Build dependencies and Android

Python 3.10 or newer generates verified presentation byte includes and creates
the deterministic game-resource archive for desktop executables. All native
builds require the Python interpreter; no imaging packages are needed to embed
the committed resources. Set `-DPython3_EXECUTABLE=/path/to/python` if discovery fails.
Editable assets remain in the source tree; players do not need a loose asset
folder. Optional artwork-generation tools under `tools/` are not build
dependencies; the UI baker additionally requires Pillow, NumPy and SciPy.

For Android, supply SDL3 at `third_party/SDL3`, then open `android/` in Android
Studio. The Gradle project specifies SDK/NDK requirements and builds the same
native CMake project. Release APKs and bundles require a private signing key;
there is no fallback to the development key. `assembleDebug` remains available
for local development.

Direct-download APKs default to **ARM64 (`arm64-v8a`) only**. From `android/`,
use `gradlew.bat assembleRelease` on Windows or `./gradlew assembleRelease` on
Linux/macOS. For the future Play Store distribution, include all supported ABIs
in the App Bundle:

```sh
./gradlew bundleRelease -PtargetAbis=arm64-v8a,armeabi-v7a,x86_64
```

Google Play delivers the matching architecture to each device. Custom builds
can select any supported subset with `-PtargetAbis=...`; the default does not
remove ARM32 or x86-64 build support.

Use `-PpythonExecutable=PATH` when Python is not available as `python`. This selects
the host interpreter for both game archives and CMake's baked-resource generation.
Android application builds disable desktop check targets.

Release signing reads `~/AndroidSigning/openminotaur-signing.json`, or the file
selected by `-PandroidSigningFile=PATH` / `OPENMINOTAUR_SIGNING_FILE`. The private
JSON contains `storeFile` (absolute keystore path), `storePassword`, `keyAlias`,
`keyPassword`, and optional `storeType` (default `PKCS12`). Keep this file and the
keystore outside the checkout. Never commit them or include them in packages.
CI may instead supply `OPENMINOTAUR_SIGNING_STORE_FILE`,
`OPENMINOTAUR_SIGNING_STORE_PASSWORD`, `OPENMINOTAUR_SIGNING_KEY_ALIAS`,
`OPENMINOTAUR_SIGNING_KEY_PASSWORD` and optional `OPENMINOTAUR_SIGNING_STORE_TYPE`.
The key password defaults to the store password. `:app:checkReleaseSigning`
checks that required settings and the key file are present without printing
credentials; the actual signing task verifies the key and password.

The project release certificate SHA-256 fingerprint is:

```text
2723044d8c20a0e7bac935471407c10c238841811bb9e1b7721bb16f7fc0feb1
```

Use `apksigner verify --print-certs APK` to inspect a downloaded APK. Builds signed
with your own key will have a different fingerprint.

Platform and physical-device qualification is ongoing.

### Standalone games

Set `MINO_STANDALONE_GAME` to build one game without iOX, the collection title,
LiveSynth, LiveWidgets, CRT/scanline filters or other games' assets:

```sh
cmake -S . -B build-minotron -DMINO_STANDALONE_GAME=minotron -DSDL3_SOURCE_DIR=/path/to/SDL3
cmake --build build-minotron --config Release --target minotron
```

Valid IDs are `minotron`, `minorescue`, `goatup`, `minos`, `gridrunner`,
`gridrunner-classic`, `fiveaday`, `superoxwars`, `deflex` and `goatup2`.
On desktop, `MINO_STANDALONE_GAME=all` and target `standalone-games` build
all ten separate executables. Each executable embeds only its own game assets;
Classic shares Gridrunner's asset set and engine family.

In `android/`, add `-PstandaloneGame=minotron` to `assembleRelease`. Each game
has a distinct application ID and title, its original icon, and an isolated
output under `app/build-standalone/<game>/outputs/apk/`. A per-game Gradle
variant keeps collection and standalone package outputs independent.
Standalone APKs use the same ARM64 default and `targetAbis` override.

Standalone presentation uses fixed collection defaults: 4:3/3:4, Hi-res,
black letterboxing, default controller mapping/dead zone and enabled touch.
Android uses Native orientation, locked to the active game's axis; desktop
uses Horizontal. Collection settings files and `--set` overrides are not used.
Original in-game effects, local scores/achievements, game settings and editor
file access remain available. Exit and title-screen Back close the standalone
application; the in-game Title action still returns to
the game's title. Saves use an independent per-game application folder;
`--data-dir PATH` can select a different folder.

## Play and settings

Launch the application to open iOX. Use the D-pad or left stick to navigate,
the bottom face button to confirm and the right face button to go back.
Mouse and touch activate the on-screen controls. Keyboard arrows navigate;
Enter or Space confirms and Escape goes back or pauses.
On Windows, Alt+Enter toggles windowed/borderless fullscreen in the collection
and standalone games.

Each pause menu offers separate **Title** and **Exit** actions. Exit returns to
iOX; the right face button also returns to iOX from a game's title. Game-specific
control choices remain available where appropriate. Gridrunner's default Mode 1
pairs normal touch with fast controller movement; holding the bottom face button
halves controller speed. Mode 2 pairs accelerated touch with slower controller
movement; holding that button restores full speed. Super Ox Wars also offers
precision movement while holding the bottom face button. Its right stick leans
the world left/right, affecting layered scenery and enemy bullets. Centering the
stick returns control to physical tilt on devices with an accelerometer.
With both an accelerometer and controller connected, its pause menu also offers
**TILT ON / R STICK** to disable physical tilt while retaining right-stick input.

Minotron remembers the last mode used to start a game. Without a saved choice,
it defaults to Normal with a controller, or Simplified without one.

iOX Options controls aspect, display orientation, filtering, wallpapers and
controller mapping. LiveWidgets are on by default and can be toggled under
**Options → Display**. The available letterbox space and the current game mode
determine which widgets appear. A controller or desktop keyboard enables menu
focus highlighting. Touch-only devices retain the normal menu artwork.
Android phone/tablet-class touchscreen devices default to
Native orientation: title and iOX follow the device orientation. On first launch,
landscape with a connected controller instead defaults to Horizontal. The initial
choice is saved. Explicit saved
orientation settings take precedence; desktop and TV-class devices retain the
Horizontal default. The platform applies device mapping and orientation before
modules receive input, so games work in their own coordinate systems.
CRT 1 uses the lighter CRT Consumer S-Video filter; CRT 2 uses CRT Royale.
Both use flat screens, with scanlines aligned to the screen.

During a game, press **View / Select** on a controller or **F1** on Windows
to open the in-game iOX menu. It pauses the game and gives access to **Display**
and **Control** settings. Use View / Select again to resume or choose **Exit to iOX** to return
to the launcher. The menu is available with LiveWidgets turned off.

In the collection, choose **Suspend and Exit** during active play to keep one
suspended run for that game across app restarts. The next time you launch that
game, choose **Resume Suspended Game** to restore it or **Start New Game** to
discard it. Either choice uses up the slot.

Settings, scores, achievements and saves use SDL's per-user application folder.
`minotaur --version` prints the release version.
`minotaur --list` prints the data location and available games. Use
`--data-dir /path/to/data` to select another location, or `--game ID` to launch
directly. Game IDs are `minorescue`, `minotron`, `goatup`, `minos`, `gridrunner`,
`gridrunner-classic`, `fiveaday`, `superoxwars`, `deflex` and `goatup2`.

### Reading the guides

Open **Infostand** from the iOX dock and select a cover. On a controller, press
left or right to turn pages, press the confirm button to zoom, and use the right
stick to pan the enlarged page. On a touchscreen, tap the page arrows to turn,
double-tap or pinch to zoom, and drag to pan. **Shelf** returns to the guides.
The red **About OpenMinotaur** pamphlet at the end opens the scrollable project
information and donation link.

## Source layout

| Location | Responsibility |
| --- | --- |
| `engine/include/neon`, `engine/src`, `engine/foundation` | Shared math, resources, drawing, effects, audio, input and reusable mechanisms |
| `engine/bindings` | Module-facing names and adapters, with explicit early/late-engine differences |
| `cores` | Game hosts, game-specific behavior, input response, menus, persistence and backend composition |
| `reconstruction/{minos,gridrunner,deflex}` | Game rules and data used by the corresponding cores |
| `platform` | SDL application, devices, iOX, display transforms, filters and bundled-resource access |
| `shared` | Local score and collection achievement storage |
| `tests` and component test directories | Source-rule, captured-execution and regression checks |
| `assets`, `tools` | Editable resources and build/artwork generation |

See [the engine guide](engine/README.md) and [module guide](cores/README.md).
Game rules remain in modules; sharing a mechanism does not imply identical
timing, random streams, allocation policies or voice limits in every game.

## Evidence and limits

The code reconstructs iOS behavior, using Android symbols and implementations
as supporting evidence. Comments retain numerical constraints, source
correspondence, intentional adaptations and unresolved meanings where useful.
Source review, captured-original comparisons and port regression tests establish
different kinds of evidence; passing tests does not prove every original state
or every device. Physical motion-control checks and wider platform testing remain.

The standalone engine checks need no SDL window or GPU:

```sh
cmake -S engine -B build-engine
cmake --build build-engine --config Release
ctest --test-dir build-engine -C Release --output-on-failure
```

Game and real-graphics checks are optional CMake targets, excluded from normal
application builds. They require their supplied fixtures or bundled game assets
as indicated by the test's command-line arguments. Fixtures distinguish captured
original execution from independently calculated rules and saved port references.

## Copyright and licenses

Project contributors offer their own original contributions under
[0BSD](LICENSES/0BSD.txt), to the extent they hold the necessary rights. Credit
is appreciated, not required by that grant.

Jeff Minter has authorized publication of this project as open source.
Llamasoft and the other original rights holders retain copyright and other IP
rights in their games, reconstructed original material and assets. Re-use of
original game assets requires explicit permission from the relevant copyright
holder unless already authorized or permitted by law. Inclusion here is not a
general asset-reuse license.

Read [the licensing scope and retained rights](LICENSE.txt) and
[third-party notices](THIRD-PARTY-NOTICES.txt). Existing library, shader and font
licenses remain applicable; this is not a blanket 0BSD license for every file.

## Collection startup

The collection opens with a WidgetML title over the Vaporwave Neon scene. Tap or
press a button to fade into iOX. Direct `--game ID` launches bypass the title.
`MINO_LIVE_WIDGETS=OFF` builds the shell without the title presentation services.
See [live widgets](modules/live_widgets/README.md) for the resource and host API.

## Motion and controller options

Tilt Calibration in iOX Controls saves a comfortable neutral position for every
game with tilt input. Hold the device still and tap or press a button to confirm.
Controller sticks and triggers are independent of this calibration.

Minos and Super Ox Wars accept right-stick horizontal movement and RT minus LT
for world influence. Equal trigger pressure cancels. Minos keeps its face-button
thrust control. Its pause menu offers phone, tablet and mirrored-tablet touch
layouts, touch disabling when a controller is connected, and a tilt toggle when
both tilt and a controller are available. A single visible toggle is centered.
Controller remapping includes both triggers and Start. View / Select opens the
in-game iOX menu. Goat Up 2 touch controls retain their movement/jump
roles until release and adjust their floating origin only for real return strokes,
preventing a stationary or jittering hold from fading to zero movement.

## Validation

With `BUILD_TESTING=ON`, build and run the registered suite with:

```sh
cmake --build build --config Release --target check --parallel
```

Set `MINO_GRAPHICS_CHECKS=ON` to include desktop graphics integration checks.
See [tests/README.md](tests/README.md) for fixture evidence, scratch outputs and
manual developer tools. Checks retain assertions in Release builds. Project-owned
targets enable compiler warnings; vendor targets keep their own warning policy.
Numeric source behavior uses the shared `neon_source_numeric` build contract.
