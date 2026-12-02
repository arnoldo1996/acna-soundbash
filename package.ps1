[CmdletBinding()]
param(
    [switch]$SkipBuild,
    [switch]$KeepStaging
)

$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$buildDir = Join-Path $root "build"
$version = "0.8.1"
$distDir = Join-Path $root "dist"
$stage = Join-Path $distDir "SOUNDBASH_${version}_Windows_x64"

if (-not $SkipBuild) {
    & (Join-Path $root "build.ps1")
    if ($LASTEXITCODE -ne 0) { throw "Build failed." }
}

$vst3 = Join-Path $buildDir "SOUNDBASH_artefacts\Release\VST3\ACNA SOUNDBASH.vst3"
$standalone = Join-Path $buildDir "SOUNDBASH_artefacts\Release\Standalone\ACNA SOUNDBASH.exe"

if (-not (Test-Path $vst3)) { throw "VST3 bundle not found. Build first." }
if (-not (Test-Path $standalone)) { throw "Standalone executable not found. Build first." }

if (Test-Path $stage) {
    Remove-Item -Recurse -Force $stage
}

New-Item -ItemType Directory -Path (Join-Path $stage "VST3") -Force | Out-Null
Copy-Item -Path $vst3 -Destination (Join-Path $stage "VST3\ACNA SOUNDBASH.vst3") -Recurse -Force
Copy-Item -Path $standalone -Destination (Join-Path $stage "ACNA SOUNDBASH.exe") -Force
Copy-Item -Path (Join-Path $root "README.md") -Destination $stage -Force
Copy-Item -Path (Join-Path $root "docs") -Destination (Join-Path $stage "docs") -Recurse -Force

$zip = Join-Path $distDir "SOUNDBASH_${version}_Windows_x64.zip"

if (Test-Path $zip) {
    Remove-Item $zip -Force
}

Compress-Archive -Path (Join-Path $stage "*") -DestinationPath $zip -Force

if (-not $KeepStaging) {
    Remove-Item -LiteralPath $stage -Recurse -Force
}

Write-Host ""
Write-Host "Packaged SOUNDBASH $version"
if ($KeepStaging) {
    Write-Host "  Folder: $stage"
}
Write-Host "  ZIP:    $zip"
Write-Host ""
Write-Host "The VST3 bundle can be copied to C:\Program Files\Common Files\VST3."
