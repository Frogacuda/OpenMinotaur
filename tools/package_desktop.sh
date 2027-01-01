#!/usr/bin/env bash
set -euo pipefail

case "$(uname -s):$(uname -m)" in
    Linux:x86_64) platform=linux-x64 ;;
    Linux:aarch64|Linux:arm64) platform=linux-arm64 ;;
    Darwin:arm64) platform=macos-arm64 ;;
    Darwin:x86_64) platform=macos-x64 ;;
    *) echo "Run this on x86-64 or ARM64 Linux, or on an Apple silicon or Intel Mac." >&2; exit 1 ;;
esac

source="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
sdl_source="${1:-$source/third_party/SDL3}"
sdl_source="$(cd "$sdl_source" && pwd)"
test -f "$sdl_source/CMakeLists.txt"
version="$(sed -n 's/^project(OpenMinotaur VERSION \([^ ]*\) .*/\1/p' "$source/CMakeLists.txt")"
test -n "$version"

flags=(-G Ninja -DCMAKE_BUILD_TYPE=Release -DSDL3_SOURCE_DIR="$sdl_source"
    -DSDL_STATIC=ON -DSDL_SHARED=OFF -DMINO_DESKTOP_PACKAGE=ON)
if [[ "$platform" == macos-* ]]; then
    flags+=(-DCMAKE_OSX_DEPLOYMENT_TARGET=13.0)
fi

full_build="$source/build-release-$platform-full"
games_build="$source/build-release-$platform-games"
cmake -S "$source" -B "$full_build" "${flags[@]}"
cmake -S "$source" -B "$games_build" "${flags[@]}" -DMINO_STANDALONE_GAME=all
cmake --build "$full_build" --target minotaur --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-4}"
cmake --build "$games_build" --target standalone-games --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-4}"
for build in "$full_build" "$games_build"; do
    cmake --build "$build" --target check-build --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-4}"
    check_flags=(--test-dir "$build" -C Release --output-on-failure)
    if [[ "$platform" == macos-* ]]; then
        # The original Minos reference captures with this label require glibc/libm.
        check_flags+=(-LE '^glibc$')
    fi
    SDL_AUDIODRIVER=dummy SDL_VIDEODRIVER=dummy ctest "${check_flags[@]}"
done

output="$source/build-release-archives"
work="$(mktemp -d)"
trap 'rm -rf -- "$work"' EXIT
mkdir -p "$output"
cd "$work"

for edition in full individual-games; do
    if [[ "$edition" == full ]]; then
        build="$full_build"
        expected=1
    else
        build="$games_build"
        expected=10
    fi
    name="OpenMinotaur.$version-$edition-$platform"
    cmake --install "$build" --config Release --prefix "$work/$name" --component minotaur-desktop
    if [[ "$platform" == macos-* ]]; then
        apps=("$name"/*.app)
        [[ "${#apps[@]}" -eq "$expected" ]]
        for app in "${apps[@]}"; do
            codesign --force --sign - "$app"
        done
        archive="$name.zip"
        ditto -c -k --sequesterRsrc --keepParent "$name" "$output/$archive"
        ditto -x -k "$output/$archive" verified
        executables=(verified/"$name"/*.app/Contents/MacOS/*)
    else
        archive="$name.tar.gz"
        tar -czf "$output/$archive" "$name"
        mkdir -p verified
        tar -xzf "$output/$archive" -C verified
        executables=()
        for path in verified/"$name"/*; do
            if [[ -f "$path" && -x "$path" ]]; then
                executables+=("$path")
            fi
        done
    fi
    test "${#executables[@]}" -eq "$expected"
    for executable in "${executables[@]}"; do
        "$executable" --version
        if [[ "$platform" == macos-* ]]; then
            arch="${platform#macos-}"
            [[ "$arch" != x64 ]] || arch=x86_64
            [[ "$(lipo -archs "$executable")" == "$arch" ]]
            codesign --verify --strict "${executable%/Contents/MacOS/*}"
        else
            # Render from the extracted package with software OpenGL and isolated user data.
            LIBGL_ALWAYS_SOFTWARE=1 SDL_AUDIODRIVER=dummy SDL_VIDEODRIVER=x11 xvfb-run -a "$executable" \
                --data-dir "$work/user-data" --window 960x540 --frames 4 --screenshot "$work/smoke.png"
            test -s "$work/smoke.png"
            rm "$work/smoke.png"
        fi
    done
    (cd "$output" && shasum -a 256 "$archive" > "$archive.sha256")
done
echo "Desktop release archives and checksums are in $output"
