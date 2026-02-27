# Open3D ICP Fallback Native

This project exports `ClevisOpen3dIcpFallback.dll` for Open3D ICP fallback.

## Build prerequisites

- Visual Studio 2022 C++ toolset (`v143`)
- Open3D C++ SDK (headers and import library)

Set MSBuild properties before build:

- `Open3DIncludeDir` = Open3D header directory (contains `open3d/Open3D.h`)
- `Open3DLibDir` = Open3D import library directory (contains `Open3D.lib`)
- `Open3DBinDir` = Open3D runtime DLL directory (optional, copied after build)

## Build example

```powershell
msbuild .\Clevis.Open3dIcpFallbackNative\Clevis.Open3dIcpFallbackNative.vcxproj /t:Build /p:Configuration=Release;Platform=x64;Open3DIncludeDir="<Open3D include>";Open3DLibDir="<Open3D lib>";Open3DBinDir="<Open3D bin>"
```

Build outputs are generated under:

- `Clevis.Open3dIcpFallbackNative\bin\Release\`

The build script also generates zip artifacts for runtime-only extraction:

- `ClevisOpen3dIcpFallback.dll.zip`
- `Open3D.dll.zip`
- `tbb12.dll.zip`

To integrate with Clevis, copy the zip artifacts into `Clevis.Api/Libs/Open3dIcpFallback/`.

## Initial transform behavior

`ClevisOpen3dIcp_EstimatePointCloudShift` consumes the provided initial transform as the ICP start transform and returns `delta_transform = final_transform * inverse(initial_transform)`.
