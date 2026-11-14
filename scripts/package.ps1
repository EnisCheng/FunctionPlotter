param(
    [switch]$SkipBuild
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
$version = "1.0.0"
$ucrt = "C:\msys64\ucrt64"
$cmake = Join-Path $ucrt "bin\cmake.exe"
$gxx = Join-Path $ucrt "bin\g++.exe"
$windres = Join-Path $ucrt "bin\windres.exe"
$build = Join-Path $root "build"
$bin = Join-Path $build "bin"
$dist = Join-Path $root "dist"
$portableName = "FunctionPlotter-$version-win64-portable"
$portableDir = Join-Path $dist $portableName
$portableZip = Join-Path $dist "$portableName.zip"
$installerExe = Join-Path $dist "FunctionPlotter-Setup-$version-win64.exe"

$env:PATH = "$ucrt\bin;$env:PATH"

if (-not $SkipBuild) {
    & (Join-Path $PSScriptRoot "build.ps1") -Test
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
}

if (-not (Test-Path (Join-Path $bin "FunctionPlotter.exe"))) {
    throw "FunctionPlotter.exe was not built."
}
foreach ($tool in @($gxx, $windres)) {
    if (-not (Test-Path $tool)) {
        throw "Missing build tool: $tool"
    }
}

if (Test-Path $dist) {
    Remove-Item -Recurse -Force $dist
}
New-Item -ItemType Directory -Force -Path $dist | Out-Null

# Portable folder and ZIP.
New-Item -ItemType Directory -Force -Path $portableDir | Out-Null
Copy-Item (Join-Path $bin "FunctionPlotter.exe") $portableDir
Get-ChildItem $bin -Filter "*.dll" | Copy-Item -Destination $portableDir
Copy-Item -Recurse (Join-Path $bin "assets") (Join-Path $portableDir "assets")
Copy-Item (Join-Path $root "README.md") $portableDir
Copy-Item (Join-Path $root "README.en.md") $portableDir
Copy-Item (Join-Path $root "CHANGELOG.md") $portableDir
Copy-Item (Join-Path $root "LICENSE") $portableDir
if (Test-Path (Join-Path $root "docs")) {
    Copy-Item -Recurse (Join-Path $root "docs") (Join-Path $portableDir "docs")
}

Compress-Archive -Path (Join-Path $portableDir "*") -DestinationPath $portableZip -CompressionLevel Optimal

# Uninstaller used by the installer.
$installerStage = Join-Path $build "installer-stage"
$uninstallerResource = Join-Path $build "uninstaller.rc"
$uninstallerObject = Join-Path $build "uninstaller-res.o"
$uninstallerExe = Join-Path $build "Uninstall.exe"

if (Test-Path $installerStage) {
    Remove-Item -Recurse -Force $installerStage
}
New-Item -ItemType Directory -Force -Path $installerStage | Out-Null

$iconPath = (Join-Path $root "assets\icon.ico").Replace("\", "/")
@"
1 ICON "$iconPath"
"@ | Set-Content -Path $uninstallerResource -Encoding ASCII

& $windres -O coff -i $uninstallerResource -o $uninstallerObject
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& $gxx -std=c++17 -O2 -s -municode -mwindows -static -static-libgcc -static-libstdc++ `
    (Join-Path $root "installer\uninstaller_main.cpp") $uninstallerObject `
    -o $uninstallerExe -lole32 -luuid -lshell32 -ladvapi32
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Copy-Item (Join-Path $bin "FunctionPlotter.exe") $installerStage
Get-ChildItem $bin -Filter "*.dll" | Copy-Item -Destination $installerStage
Copy-Item -Recurse (Join-Path $bin "assets") (Join-Path $installerStage "assets")
Copy-Item (Join-Path $root "README.md") $installerStage
Copy-Item (Join-Path $root "README.en.md") $installerStage
Copy-Item (Join-Path $root "CHANGELOG.md") $installerStage
Copy-Item (Join-Path $root "LICENSE") $installerStage
if (Test-Path (Join-Path $root "docs")) {
    Copy-Item -Recurse (Join-Path $root "docs") (Join-Path $installerStage "docs")
}
Copy-Item $uninstallerExe (Join-Path $installerStage "Uninstall.exe")

# The installer embeds this ZIP and extracts it with Windows' built-in tar.
$payloadZip = Join-Path $build "installer-payload.zip"
if (Test-Path $payloadZip) { Remove-Item -Force $payloadZip }
Compress-Archive -Path (Join-Path $installerStage "*") -DestinationPath $payloadZip -CompressionLevel Optimal

$installerResource = Join-Path $build "installer.rc"
$installerObject = Join-Path $build "installer-res.o"
$payloadPath = $payloadZip.Replace("\", "/")
@"
1 ICON "$iconPath"
101 RCDATA "$payloadPath"
"@ | Set-Content -Path $installerResource -Encoding ASCII

& $windres -O coff -i $installerResource -o $installerObject
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& $gxx -std=c++17 -O2 -s -municode -mwindows -static -static-libgcc -static-libstdc++ `
    (Join-Path $root "installer\installer_main.cpp") $installerObject `
    -o $installerExe -lole32 -luuid -lshell32 -lcomctl32 -ladvapi32 -lgdi32 -luser32
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host ""
Write-Host "Portable folder: $portableDir"
Write-Host "Portable ZIP:    $portableZip"
Write-Host "Installer:       $installerExe"
