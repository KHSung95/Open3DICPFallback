param(
    [string]$ClevisRepoRoot,
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"

if ([string]::IsNullOrWhiteSpace($ClevisRepoRoot)) {
    throw "ClevisRepoRoot is required. Example: -ClevisRepoRoot C:\\Users\\you\\source\\repos\\Clevis"
}

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$sourceDir = Join-Path $repoRoot (Join-Path "Clevis.Open3dIcpFallbackNative\bin" $Configuration)
$targetDir = Join-Path $ClevisRepoRoot "Clevis.Api\Libs\Open3dIcpFallback"

if (-not (Test-Path $sourceDir)) {
    throw "Build output directory not found: $sourceDir"
}

New-Item -ItemType Directory -Path $targetDir -Force | Out-Null

$required = @(
    "ClevisOpen3dIcpFallback.dll.zip",
    "Open3D.dll.zip",
    "tbb12.dll.zip"
)

foreach ($name in $required) {
    $sourcePath = Join-Path $sourceDir $name
    if (-not (Test-Path $sourcePath)) {
        throw "Required file not found: $sourcePath"
    }

    Copy-Item -Path $sourcePath -Destination (Join-Path $targetDir $name) -Force
}

Write-Host "Copied fallback binaries to: $targetDir"
