[CmdletBinding()]
param(
    [switch]$Clean,
    [switch]$SkipTests
)

$ErrorActionPreference = "Stop"
$root = $PSScriptRoot
$buildDir = Join-Path $root "build"

function Find-CMake {
    $command = Get-Command cmake -ErrorAction SilentlyContinue
    if ($command) { return $command.Source }

    $vsCMake = Get-ChildItem "C:\Program Files\Microsoft Visual Studio\2022\*\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" -ErrorAction SilentlyContinue

    if (-not $vsCMake) {
        $vsCMake = Get-ChildItem "C:\Program Files (x86)\Microsoft Visual Studio\2022\*\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe" -ErrorAction SilentlyContinue
    }

    $vsCMake = $vsCMake | Select-Object -First 1
    if ($vsCMake) { return $vsCMake.FullName }

    throw "CMake was not found. Install CMake or the Visual Studio 2022 C++ workload."
}

$cmake = Find-CMake

if ($Clean -and (Test-Path $buildDir)) {
    Write-Host "Removing $buildDir"
    Remove-Item -Recurse -Force $buildDir
}

Write-Host "Configuring SOUNDBASH..."
& $cmake -S $root -B $buildDir -G "Visual Studio 17 2022" -A x64 -DSOUNDBASH_BUILD_TESTS=ON
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed." }

# MSBuild can reuse the VST3 wrapper object when only the project version
# changes, leaving the old version embedded in the binary. Track the project
# version and force a wrapper recompile whenever it moves.
$versionStamp = Join-Path $buildDir "soundbash-version.txt"
$versionMatch = Select-String -Path (Join-Path $root "CMakeLists.txt") -Pattern 'project\(SOUNDBASH VERSION ([0-9.]+)' | Select-Object -First 1
$projectVersion = if ($versionMatch) { $versionMatch.Matches[0].Groups[1].Value } else { "" }
$previousVersion = if (Test-Path $versionStamp) { (Get-Content $versionStamp -Raw).Trim() } else { "" }

if ($projectVersion -ne "" -and $projectVersion -ne $previousVersion) {
    Write-Host "Project version is $projectVersion (was '$previousVersion'): forcing VST3 wrapper rebuild."
    Get-ChildItem (Join-Path $buildDir "SOUNDBASH_VST3.dir") -Recurse -Filter "juce_audio_plugin_client_VST3.obj" -ErrorAction SilentlyContinue |
        Remove-Item -Force
    Remove-Item (Join-Path $buildDir "SOUNDBASH_artefacts\Release\VST3\ACNA SOUNDBASH.vst3\Contents\Resources\moduleinfo.json") -Force -ErrorAction SilentlyContinue
}

Write-Host "Building VST3 and Standalone..."
& $cmake --build $buildDir --config Release --target SOUNDBASH_VST3 SOUNDBASH_Standalone -- /m
if ($LASTEXITCODE -ne 0) { throw "Plugin build failed." }

if ($projectVersion -ne "") {
    Set-Content -Path $versionStamp -Value $projectVersion -NoNewline
}

if (-not $SkipTests) {
    Write-Host "Building test targets..."
    & $cmake --build $buildDir --config Release --target SOUNDBASH_DSP_TESTS SOUNDBASH_PROCESSOR_TEST SOUNDBASH_VST3_HOST_TEST -- /m
    if ($LASTEXITCODE -ne 0) { throw "Test build failed." }

    Write-Host "Running DSP tests..."
    & (Join-Path $buildDir "SOUNDBASH_DSP_TESTS_artefacts\Release\SOUNDBASH_DSP_TESTS.exe")
    if ($LASTEXITCODE -ne 0) { throw "DSP tests failed." }

    Write-Host "Running processor integration tests..."
    & (Join-Path $buildDir "SOUNDBASH_PROCESSOR_TEST_artefacts\Release\SOUNDBASH_PROCESSOR_TEST.exe")
    if ($LASTEXITCODE -ne 0) { throw "Processor integration tests failed." }

    Write-Host "Running VST3 host validation..."
    & (Join-Path $buildDir "SOUNDBASH_VST3_HOST_TEST_artefacts\Release\SOUNDBASH_VST3_HOST_TEST.exe")
    if ($LASTEXITCODE -ne 0) { throw "VST3 host validation failed." }
}

Write-Host ""
Write-Host "Build complete."
Write-Host "  VST3:       $(Join-Path $buildDir 'SOUNDBASH_artefacts\Release\VST3\ACNA SOUNDBASH.vst3')"
Write-Host "  Installed:  C:\Program Files\Common Files\VST3\ACNA SOUNDBASH.vst3"
Write-Host "  Standalone: $(Join-Path $buildDir 'SOUNDBASH_artefacts\Release\Standalone\ACNA SOUNDBASH.exe')"
