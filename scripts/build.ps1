param(
    [string]$Configuration = "Release",
    [string]$Platform = "x64",
    [string]$Open3dVersion = "0.19.0",
    [string]$Open3dRoot = "",
    [string]$ToolsRoot = ""
)

$ErrorActionPreference = "Stop"

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$projectPath = Join-Path $repoRoot "Clevis.Open3dIcpFallbackNative\Clevis.Open3dIcpFallbackNative.vcxproj"

if (-not (Test-Path $projectPath)) {
    throw "Project file not found: $projectPath"
}

if ([string]::IsNullOrWhiteSpace($Open3dRoot)) {
    $setupScriptPath = Join-Path $PSScriptRoot "setup-open3d.ps1"
    if (-not (Test-Path $setupScriptPath)) {
        throw "Setup script not found: $setupScriptPath"
    }

    $Open3dRoot = & $setupScriptPath -Version $Open3dVersion -ToolsRoot $ToolsRoot
}

$open3dInclude = Join-Path $Open3dRoot "include"
$open3dLib = Join-Path $Open3dRoot "lib"
$open3dBin = Join-Path $Open3dRoot "bin"

if (-not (Test-Path (Join-Path $open3dInclude "open3d\Open3D.h"))) {
    throw "Open3D header is missing. Expected: $open3dInclude\open3d\Open3D.h"
}

if (-not (Test-Path (Join-Path $open3dLib "Open3D.lib"))) {
    throw "Open3D import library is missing. Expected: $open3dLib\Open3D.lib"
}

$vswhere = "C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) {
    throw "vswhere.exe not found. Install Visual Studio Build Tools 2022."
}

$msbuildPath = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -find "MSBuild\**\Bin\MSBuild.exe" | Select-Object -First 1
if ([string]::IsNullOrWhiteSpace($msbuildPath) -or -not (Test-Path $msbuildPath)) {
    throw "MSBuild.exe not found via vswhere."
}

Write-Host "MSBuild: $msbuildPath"
Write-Host "Open3D root: $Open3dRoot"

& $msbuildPath $projectPath "/t:Build" "/m" "/p:Configuration=$Configuration;Platform=$Platform;Open3DIncludeDir=$open3dInclude;Open3DLibDir=$open3dLib;Open3DBinDir=$open3dBin"

$outputDir = Join-Path $repoRoot (Join-Path "Clevis.Open3dIcpFallbackNative\bin" $Configuration)
$outputDll = Join-Path $outputDir "ClevisOpen3dIcpFallback.dll"

if (-not (Test-Path $outputDll)) {
    throw "Build completed but output DLL is missing: $outputDll"
}

Write-Host "Build completed. Output directory: $outputDir"
Write-Output $outputDir
