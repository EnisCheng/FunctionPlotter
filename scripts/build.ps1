param(
    [switch]$Clean,
    [switch]$Test
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$build = Join-Path $root "build"
$ucrt = "C:\msys64\ucrt64"
$cmake = Join-Path $ucrt "bin\cmake.exe"
$ninja = Join-Path $ucrt "bin\ninja.exe"
$gxx = Join-Path $ucrt "bin\g++.exe"

if (-not (Test-Path $cmake)) {
    throw "CMake not found: $cmake. Install the MSYS2 UCRT64 toolchain first."
}
if (-not (Test-Path $ninja)) {
    throw "Ninja not found: $ninja. Install mingw-w64-ucrt-x86_64-ninja."
}
if (-not (Test-Path $gxx)) {
    throw "g++ not found: $gxx. Install mingw-w64-ucrt-x86_64-gcc."
}

$env:PATH = "$ucrt\bin;$env:PATH"

if ($Clean -and (Test-Path $build)) {
    Remove-Item -Recurse -Force $build
}

& $cmake -S $root -B $build -G Ninja `
    -DCMAKE_PREFIX_PATH="$ucrt" `
    -DCMAKE_BUILD_TYPE=Release `
    -DCMAKE_CXX_COMPILER="$gxx" `
    -DCMAKE_MAKE_PROGRAM="$ninja"

if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

& $cmake --build $build --parallel
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

if ($Test) {
    $ctest = Join-Path $ucrt "bin\ctest.exe"
    & $ctest --test-dir $build --output-on-failure
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}

Write-Host ""
Write-Host "Build complete: " (Join-Path $build "bin\FunctionPlotter.exe") -ForegroundColor Green
