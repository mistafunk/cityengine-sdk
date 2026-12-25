# enc3mf - CityEngine SDK 3MF encoder

This PRT extension exports CGA leaf geometry as a `.3mf` file. It uses
`prtx::EncodePreparator` to triangulate faces and merge vertices, then
writes a geometry-only 3MF package through PRT's binary output callbacks.

## Build

Use CMake 3.27 or later and a C++20 toolchain that matches the
[SDK requirements](../../README.md#general-software-requirements). Like
`stlenc`, this project downloads the x64 PRT SDK 3.5.12540 for CityEngine
2026.1 by default. To use a compatible local SDK, pass
`-Dprt_DIR=<SDK cmake directory>` when configuring. Use a fresh build directory
when switching SDKs or toolchains.

CMake also fetches and statically builds [lib3mf v2.5.0](https://github.com/3MFConsortium/lib3mf/releases/tag/v2.5.0)
and its required submodules. Git and network access are required at first
configure; no separate lib3mf installation or runtime is needed.

From `examples/enc3mf` in the VS 2022 x64 Native Tools Command Prompt
with MSVC 14.44 or later:

```bat
cmake -S src -B build -G "NMake Makefiles"
cmake --build build
cmake --install build
```

On Linux with GCC 14.2 or later:

```sh
cmake -S src -B build
cmake --build build
cmake --install build
```

In CLion, load `src` as the CMake project root and use a Release profile
with the matching x64 toolchain.

The extension is installed under `install/lib` as `prt_enc3mf.dll` on Windows
or `libprt_enc3mf.so` on Linux. Use `cmake --build build --target package`
to create a ZIP instead.

## Load the extension

Pass `install/lib` as an extension search path to `prt::init`, or copy the
library into the CityEngine PRT client plugin's `lib` directory, as described
in the `stlenc` instructions for [Windows](../stlenc/README_windows.md#installation-instructions-for-cityengine)
and [Linux](../stlenc/README_linux.md#installation-instructions-for-cityengine).
The registered ID is `com.esri.prt.examples.ThreeMFEncoder`.

### Deploy directly to CityEngine (Windows)

Close CityEngine, then build the optional target from the existing build
directory (or select the `install_into_cityengine` target in CLion):

```bat
cmake --build build --target install_into_cityengine
```

The target builds and copies only `prt_enc3mf.dll` into the native PRT
plug-in's `lib` directory, including installations with a versioned plug-in
directory name. It defaults to `C:\Program Files\ArcGIS\CityEngine2026.1`;
set `CITYENGINE_ROOT` in CMake to use a different, SDK-compatible
installation. Windows may require an elevated prompt to write to Program
Files. Normal installs and ZIP packaging do not deploy to CityEngine.

## Export

Select **3MF Encoder** in CityEngine or use its registered ID with PRT.
The `baseName` option controls the file name (default `model.3mf`).
The encoder applies instance transforms and converts CityEngine's Y-up
meters to Z-up millimeters, preserving model dimensions. Each prepared mesh
is written as a separate build item. Materials, textures, and print-scale
adjustment are not exported.

Triangulation and vertex merging don't make a mesh watertight. Export
does not remove degenerate faces, repair winding or open edges, or resolve
intersecting shells. Validate the resulting model before printing.
