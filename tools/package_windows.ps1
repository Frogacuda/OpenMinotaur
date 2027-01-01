param([Parameter(Mandatory)][string] $SdlSource)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$source = Split-Path -Parent $PSScriptRoot
$sdlPath = (Resolve-Path -LiteralPath $SdlSource).Path
$projectLine = Select-String -LiteralPath "$source/CMakeLists.txt" -Pattern '^project\(OpenMinotaur VERSION ([0-9.]+) '
$version = $projectLine.Matches[0].Groups[1].Value
$flags = @('-A', 'x64', "-DSDL3_SOURCE_DIR=$sdlPath", '-DSDL_STATIC=ON',
    '-DSDL_SHARED=OFF', '-DMINO_DESKTOP_PACKAGE=ON', '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded')

$output = New-Item -ItemType Directory -Force -Path "$source/build-release-archives"
$env:SDL_AUDIODRIVER = 'dummy'
$env:SDL_VIDEODRIVER = 'dummy'
$parallel = $env:CMAKE_BUILD_PARALLEL_LEVEL
if (-not $parallel) { $parallel = 4 }

$editions = @(
    @{ Name = 'full'; AppTarget = 'minotaur'; Count = 1; Flags = @() },
    @{ Name = 'individual-games'; AppTarget = 'standalone-games'; Count = 10; Flags = @('-DMINO_STANDALONE_GAME=all') }
)
foreach ($edition in $editions) {
    $build = "$source/build-release-windows-$($edition.Name)"
    $editionFlags = $edition.Flags
    cmake -S $source -B $build @flags @editionFlags
    cmake --build $build --config Release --target $edition.AppTarget --parallel $parallel -- /nr:false
    cmake --build $build --config Release --target check --parallel $parallel -- /nr:false

    $name = "OpenMinotaur.$version-$($edition.Name)-windows-x64"
    cmake --install $build --config Release --prefix "$build/$name" --component minotaur-desktop
    $executables = @(Get-ChildItem -LiteralPath "$build/$name" -Filter '*.exe' -File)
    if ($executables.Count -ne $edition.Count) {
        throw "Expected $($edition.Count) executables in $name, found $($executables.Count)."
    }
    foreach ($executable in $executables) {
        $process = Start-Process -FilePath $executable.FullName -ArgumentList '--version' -WindowStyle Hidden -Wait -PassThru
        if ($process.ExitCode -ne 0) { throw "$($executable.Name) failed its launch check." }
    }
    $archive = Join-Path $output.FullName "$name.zip"
    Push-Location -LiteralPath $build
    try {
        cmake -E tar cf $archive --format=zip -- $name
    } finally {
        Pop-Location
    }
    $hash = (Get-FileHash -LiteralPath $archive -Algorithm SHA256).Hash.ToLowerInvariant()
    Set-Content -LiteralPath "$archive.sha256" -Encoding ascii -Value "$hash  $name.zip"
}
