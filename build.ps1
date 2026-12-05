<#
.SYNOPSIS
    Build CrosshairRefEventFix.dll.
.DESCRIPTION
    Enters a Visual Studio developer shell (so cmake, ninja and cl.exe are on PATH), then runs the
    CMake preset. The DLL lands in build\release\CrosshairRefEventFix.dll. With -Stage it is also
    copied to deploy\SKSE\Plugins\, the mod as a mod manager installs it.

    Run it from the Bash tool:
      powershell.exe -ExecutionPolicy Bypass -File ./build.ps1 [-Stage] > "$LOG" 2>&1
#>
param(
    [switch]$Stage
)
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

if (-not $env:VCPKG_ROOT) {
    throw "VCPKG_ROOT is not set (a vcpkg checkout, D:\repos\vcpkg on the owner's PC)."
}
if (-not (Get-Command cl.exe -ErrorAction SilentlyContinue)) {
    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if ($vs) {
            Import-Module (Join-Path $vs "Common7\Tools\Microsoft.VisualStudio.DevShell.dll")
            Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments "-arch=x64 -host_arch=x64" | Out-Null
        }
    }
}
foreach ($tool in @("cmake", "ninja", "cl")) {
    if (-not (Get-Command $tool -ErrorAction SilentlyContinue)) {
        throw "$tool not found: Visual Studio 2022 with the C++ workload is needed."
    }
}

# cmake writes progress to stderr; under Windows PowerShell 5.1 that would stop the script.
$ErrorActionPreference = "Continue"
cmake --preset release
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
cmake --build --preset release
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

if ($Stage) {
    $dest = Join-Path $PSScriptRoot "deploy\SKSE\Plugins"
    New-Item -ItemType Directory -Force $dest | Out-Null
    Copy-Item (Join-Path $PSScriptRoot "build\release\CrosshairRefEventFix.dll") $dest -Force
    Write-Host "Staged CrosshairRefEventFix.dll in deploy\SKSE\Plugins"
}
exit 0
