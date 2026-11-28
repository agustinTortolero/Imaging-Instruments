# Imaging Instruments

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

For CPU-only headless use cpu for all three commands. To use CUDA 12.4 in a fresh shell, add -VCToolsVersion 14.38 to the activation command when installed as a VS component. On the recorded machine use -PortableToolset with the verified 14.38 path in [the environment record](docs/dev/environment.md). Supply -DCMAKE_LINKER=$env:IMAGING_LINKER when configuring a portable toolset to link against the current VS libraries. Override CUDACXX if multiple CUDA toolkits are installed. Toolchain changes require a fresh build directory.

```powershell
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

The runner accepts an operation name, cpu/cuda/auto, input path and output path. It prints the actual backend on success and returns nonzero on failure. PNG preserves exact pixels for validation. See [algorithm contracts](docs/algorithms.md), [architecture](docs/architecture.md) and [the validation report](docs/dev/architecture-repair-report.md).
