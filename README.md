# Imaging Instruments

Imaging Instruments is a Qt desktop application for filtering, enhancing and inspecting images. Its modular instruments and headless `imaging-run` CLI share an OpenCV processing core. The CPU backend implements the image operations, and the optional CUDA backend runs the 3×3 vector median filter (VMF).

```mermaid
flowchart LR
    GUI[Qt desktop app] --> Worker[Qt worker]
    Worker --> Plugins[Instrument plugins]
    Worker --> Core[Processing core]
    Plugins -->|Built-in instruments| Core
    CLI[imaging-run CLI] --> Core
    Core --> CPU[CPU backend]
    Core --> CUDA[Optional CUDA VMF]
```

Build the image-processing runner, the Qt desktop application, or both with CMake 3.21+, Ninja, C++17 and OpenCV. The default CPU build needs the OpenCV core, imgproc and imgcodecs components. OpenMP is detected when available. Presets write to a sibling imaging-build directory. Use an external -B path to override it.

| Preset | Products |
| --- | --- |
| cpu | CPU library, processing service, imaging-run and tests |
| gui | CPU products, Qt 6 Widgets/Concurrent application and instrument modules |
| cuda | GUI plus CUDA VMF, SM 89 by default. Override CMAKE_CUDA_ARCHITECTURES for another supported GPU. |

## Windows

Start a fresh PowerShell session. Supply the paths to your x64 MSVC Qt kit and the OpenCV directory containing its import libraries and OpenCVConfig.cmake. The script activates VS through vswhere and makes runtime DLLs available in this shell. The following paths illustrate the tested installation.

```powershell
& ./tools/windows-env.ps1 -QtRoot C:/Qt/6.10.3/msvc2022_64 -OpenCVDir C:/opencv/opencv/build/x64/vc16/lib
cmake --preset gui
cmake --build --preset gui
ctest --preset gui
../imaging-build/gui/bin/Imaging_Instruments.exe
```

For headless CPU processing, use `cpu` for all three preset commands. For CUDA 12.4, start a fresh PowerShell session and choose the activation that matches your MSVC installation. Set `CUDACXX` to the desired nvcc executable if several toolkits are installed. Use a fresh build directory when changing compilers.

- **Visual Studio component.** If VS Installer provides the v143 14.38 x64 toolset, add `-VCToolsVersion 14.38` to the activation command above. With matching libraries, configure with `cmake --preset cuda`. The developer environment supplies the selected compiler and linker.
- **Portable 14.38 toolset (validated).** Set `$vcRoot` to the extracted toolset root containing `bin/Hostx64/x64/cl.exe` and `include/vector` in a VS-shaped tree. Activate the installed VS environment and overlay the portable compiler as shown below. The helper saves the installed linker in `IMAGING_LINKER` before the overlay changes `PATH`. Pass that linker to CMake so the 14.38 compiler can link the newer installed VS libraries.

```powershell
& ./tools/windows-env.ps1 -QtRoot C:/Qt/6.10.3/msvc2022_64 -OpenCVDir C:/opencv/opencv/build/x64/vc16/lib -PortableToolset $vcRoot
cmake --preset cuda "-DCMAKE_LINKER=$env:IMAGING_LINKER"
cmake --build --preset cuda
ctest --preset cuda
$bin = "../imaging-build/cuda/bin"
compute-sanitizer --tool memcheck --leak-check full --error-exitcode 9 "$bin/core-tests.exe" cuda
compute-sanitizer --tool initcheck --error-exitcode 9 "$bin/core-tests.exe" cuda
```

The allocation-failure test deliberately requests an impossible second allocation. Run it with CTest. An explicit GPU configuration requires real hardware for its GPU tests. A missing device produces a failed verification. To smoke-test a new kit independently, configure tools/preflight in a separate directory, build, and run ctest --test-dir there. Add -DIMAGING_CUDA=ON -DCMAKE_CUDA_ARCHITECTURES=89 for the device readback probe.

## Linux

On Ubuntu install the distribution's C++ compiler, cmake, ninja-build, libopencv-dev and qt6-base-dev (GUI only). Alternatively point CMAKE_PREFIX_PATH and PATH at a user-owned development prefix. Use the same configuration/build/test presets.

```sh
cmake --preset cpu
cmake --build --preset cpu
ctest --preset cpu
../imaging-build/cpu/bin/imaging-run vmf_l1_3x3 cpu input.png output.png
```

Use the gui preset to build the desktop app and locally installed plugins. For a CUDA-enabled headless configuration, configure the cpu preset with -DIMAGING_CUDA=ON -DCMAKE_CUDA_ARCHITECTURES=89 in a distinct build directory. Build and test that directory explicitly. A deployment prefix can be staged using cmake --install BUILD_DIR --prefix INSTALL_DIR. Provide the matching Qt/OpenCV runtime libraries through the installation or process environment. The executables find instrument modules in the instruments directory beside them. Override with IMAGING_INSTRUMENT_PATH for a custom module directory.

### Validated WSL2 CUDA configuration

Run these commands from the repository root in Ubuntu 24.04 WSL2 with NVIDIA GPU access. The verified dependency prefix was `~/.cache/imaging-a0-a6/deps` (OpenCV 5.1.0, Qt 6.12.1 and Ninja). A separate `cuda-debug` prefix supplied nvcc 12.4.131. Activate the prefixes in the same shell for configuration, build and testing. The explicit compiler selections use system GCC 13 for C++ and GCC 12 as the nvcc host. Both link steps search the dependency prefix for shared libraries.

```sh
D="$HOME/.cache/imaging-a0-a6"
B="$D/cuda-system-host"
export PATH="$D/deps/bin:$PATH"
export CMAKE_PREFIX_PATH="$D/deps"
export LD_LIBRARY_PATH="$D/deps/lib"
cmake --preset cuda -B "$B" \
  -DCMAKE_CXX_COMPILER=/usr/bin/g++-13 \
  -DCMAKE_CUDA_COMPILER="$D/cuda-debug/bin/nvcc" \
  -DCMAKE_CUDA_HOST_COMPILER=/usr/bin/g++-12 \
  -DCMAKE_EXE_LINKER_FLAGS="-L$D/deps/lib" \
  -DCMAKE_MODULE_LINKER_FLAGS="-L$D/deps/lib"
cmake --build "$B" -j4
ctest --test-dir "$B" --output-on-failure --timeout 300
```

The runner accepts an operation name, cpu/cuda/auto, input path and output path. It prints the actual backend on success and returns nonzero on failure. PNG preserves exact pixels for validation. See [algorithm contracts](docs/algorithms.md), [architecture](docs/architecture.md) and [the validation summary](docs/dev/validation.md).
