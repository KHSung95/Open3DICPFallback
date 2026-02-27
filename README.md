# Open3DICPFallback

Native Open3D ICP fallback project extracted from Clevis for independent build and distribution.

## Goal

- Keep this repository build-ready so only source code changes are needed.
- Build and publish runtime zip artifacts for Clevis fallback loading.

## Quick start (Windows)

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\build.ps1
```

The command does the following:

1. Downloads a prebuilt Open3D SDK package if it is missing.
2. Builds `Clevis.Open3dIcpFallbackNative` with MSBuild.
3. Places outputs under `Clevis.Open3dIcpFallbackNative\bin\Release\`.
4. Creates compressed runtime artifacts:
   - `ClevisOpen3dIcpFallback.dll.zip`
   - `Open3D.dll.zip`
   - `tbb12.dll.zip`

## Deploy to Clevis

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\deploy-to-clevis.ps1 -ClevisRepoRoot "C:\Users\<you>\source\repos\Clevis"
```

Copied files:

- `ClevisOpen3dIcpFallback.dll.zip`
- `Open3D.dll.zip`
- `tbb12.dll.zip`

## Project path

- `Clevis.Open3dIcpFallbackNative/`
