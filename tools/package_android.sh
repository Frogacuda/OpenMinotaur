#!/usr/bin/env bash
set -euo pipefail

version="${1:?Supply the OpenMinotaur version}"
build_type="${2:?Supply debug or release}"
case "$build_type" in
    debug) task=assembleDebug ;;
    release) task=assembleRelease ;;
    *) echo "Unknown Android build type: $build_type" >&2; exit 1 ;;
esac

source="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
output="$source/build-release-archives"
mkdir -p "$output"
cd "$source/android"
flags=(--no-daemon "-PappVersionName=$version" -PtargetAbis=arm64-v8a)

copy_apk() {
    local directory="$1"
    local destination="$2"
    local apks=("$directory"/*.apk)
    if [[ "${#apks[@]}" -ne 1 || ! -f "${apks[0]}" ]]; then
        echo "Expected one APK in $directory." >&2
        exit 1
    fi
    if [[ "$build_type" == release ]]; then
        "$ANDROID_HOME/build-tools/35.0.0/apksigner" verify --print-certs "${apks[0]}" |
            grep -Fx 'Signer #1 certificate SHA-256 digest: 2723044d8c20a0e7bac935471407c10c238841811bb9e1b7721bb16f7fc0feb1'
    fi
    cp "${apks[0]}" "$destination"
}

bash ./gradlew "$task" "${flags[@]}"
collection="OpenMinotaur.$version-full-arm64.apk"
if [[ "$build_type" == debug ]]; then
    collection="OpenMinotaur.$version-full-arm64-debug.apk"
fi
copy_apk "app/build/outputs/apk/$build_type" "$output/$collection"
(cd "$output" && sha256sum "$collection" > "$collection.sha256")
if [[ "$build_type" == debug ]]; then
    exit 0
fi

work="$(mktemp -d)"
trap 'rm -rf -- "$work"' EXIT
name="OpenMinotaur.$version-individual-games-android"
mkdir "$work/$name"
for game in minorescue minotron deflex goatup minos gridrunner gridrunner-classic fiveaday superoxwars goatup2; do
    bash ./gradlew "$task" "${flags[@]}" "-PstandaloneGame=$game"
    copy_apk "app/build-standalone/$game/outputs/apk/${game//-/}/release" \
        "$work/$name/OpenMinotaur.$version-$game-arm64.apk"
done
cp -R "$source/LICENSES" "$source/LICENSE.txt" "$source/THIRD-PARTY-NOTICES.txt" "$work/$name/"
(cd "$work" && cmake -E tar cf "$output/$name.zip" --format=zip -- "$name")
(cd "$output" && sha256sum "$name.zip" > "$name.zip.sha256")
