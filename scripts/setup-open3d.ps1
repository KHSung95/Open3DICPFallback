param(
    [string]$Version = "0.19.0",
    [string]$ToolsRoot = ""
)

$ErrorActionPreference = "Stop"

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
if ([string]::IsNullOrWhiteSpace($ToolsRoot)) {
    $ToolsRoot = Join-Path $repoRoot ".tools"
}

$open3dPackageName = "open3d-devel-windows-amd64-$Version"
$open3dVersionRoot = Join-Path $ToolsRoot (Join-Path "open3d" $Version)
$open3dRoot = Join-Path $open3dVersionRoot $open3dPackageName

if (Test-Path $open3dRoot) {
    Write-Host "Open3D package already exists: $open3dRoot"
    Write-Output $open3dRoot
    exit 0
}

$downloadsDir = Join-Path $ToolsRoot "downloads"
New-Item -ItemType Directory -Path $downloadsDir -Force | Out-Null
New-Item -ItemType Directory -Path $open3dVersionRoot -Force | Out-Null

$archiveName = "$open3dPackageName.zip"
$archivePath = Join-Path $downloadsDir $archiveName
$downloadUrl = "https://github.com/isl-org/Open3D/releases/download/v$Version/$archiveName"

if (-not (Test-Path $archivePath)) {
    Write-Host "Downloading Open3D package from: $downloadUrl"
    Invoke-WebRequest -Uri $downloadUrl -OutFile $archivePath
}

Write-Host "Extracting Open3D package to: $open3dVersionRoot"
Expand-Archive -Path $archivePath -DestinationPath $open3dVersionRoot -Force

if (-not (Test-Path $open3dRoot)) {
    throw "Open3D package was extracted but root path is missing: $open3dRoot"
}

Write-Host "Open3D package ready: $open3dRoot"
Write-Output $open3dRoot
