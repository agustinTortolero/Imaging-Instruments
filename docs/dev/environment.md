# Architecture repair environment

Probed on 2026-11-28 in America/Mazatlan. The exact Windows destination existed, contained zero entries including hidden files and had no Git metadata or ancestor AGENTS.md. Git advertised master at 45d13b703c2ff17bf4d5cf2d5525f62f188e894e. Cloned directly into the destination and created refactor/architecture-foundation. Both owner-specified Notion pages were readable.

| Component | Detected installation | Selection and evidence |
| --- | --- | --- |
| Host | Windows 11 25H2 26200.9974, x64 OS and process, PowerShell 7.6.9, i7-12650H (10 cores), 31.7 GiB RAM, 79.6 GiB free at bootstrap | Native Windows build and GPU validation |
| Git | 2.43.0.windows.1, Program Files/Git/cmd | Clone and local commits with existing identity |
| CMake, CTest | 3.30.1, Program Files/CMake/bin | Configure, generate and test |
| Ninja | 1.12.1 from VS Community/Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja | Used ahead of Strawberry Ninja |
| Visual Studio | Community 2022 17.14.19, discovered by vswhere, MSBuild under MSBuild/Current/Bin | x64 vcvars64.bat, MSVC 19.44.35219 CPU kit and 10.0.26100.0 x64 Windows SDK rc/headers/libs |
| MSVC CUDA host | Per-task 14.38 x64 compiler 19.38.33145 | NVIDIA's CUDA 12.4 table lists 193x. Four verified Microsoft VSIX payloads in a private VS-shaped tree. No unsupported-compiler switch. |
| Qt | C:/Qt/6.10.3/msvc2022_64, Qt6Config.cmake and release/debug DLLs | Widgets and Concurrent for active targets. Original qmake additionally requested Charts, Multimedia and MultimediaWidgets. Native x64 MSVC kit used throughout. |
| OpenCV | C:/opencv/opencv/build/include and x64/vc16/lib, world490 and world490d import libraries/DLLs | 4.9.0 x64 dynamic CRT, matching Release and Debug configuration. DLLs under x64/vc16/bin. |
| NVIDIA GPU and driver | RTX 4060 Laptop GPU, SM 8.9, WDDM 610.78. Intel UHD also present. | Driver reports CUDA UMD 13.3. Explicit compiled target 89. |
| CUDA | Program Files/NVIDIA GPU Computing Toolkit/CUDA/v12.4, nvcc 12.4.131, cuda_runtime.h, cudart.lib, Compute Sanitizer 2024.1.1 | Real kernel launch/readback, numeric comparison, memcheck and initcheck |
| CUDA tools | Nsight VSE 2024.1, Compute 2024.1.1, Systems 2023.4.4 | Used CUDA-GDB 12.4 under WSL on the same physical GPU for source/thread inspection. Nsight VSE interactive session NOT RUN. |
| Managers/caches | winget, C:/src/vcpkg, another C:/vcpkg cache, C:/Qt kits, VS package catalog | Reused existing Windows dependency installations |
| Linux | Existing Ubuntu 24.04.2 LTS x86_64, WSL2 | Existing system CMake and GCC. User-local binary environment for OpenCV, Qt, Ninja and GCC. No distro or driver changes. |

## Additions

Windows payloads came from the local Visual Studio Installer catalog under ProgramData/Microsoft/VisualStudio/Packages/_Instances. Each download.visualstudio.microsoft.com payload was checked against the catalog SHA-256 before extraction. Original URL, size and digest are in ignored evidence/portable-msvc.txt.

| Microsoft package suffix (Microsoft.VC.14.38.17.8) | Catalog version | SHA-256 |
| --- | --- | --- |
| Tools.HostX64.TargetX64.base | 14.38.33145 | ea7aeb0e6248888458d162663d7794e1d52d1ec4b9225c68472578afd99983c0 |
| Tools.HostX64.TargetX64.Res.base.enu | 14.38.33145 | aad782d941d1af8de389cda8eaebc5278b2af194fba6f7fd8fa87037095d5e27 |
| CRT.Headers.base | 14.38.33134 | 67b5af7f7593c4cc240b73756468394b2858ecd4d75aecd8d67978cd1bdf92bd |
| CRT.x64.Desktop.base | 14.38.33136 | 1c99d095c9d085caa07b08c2683ea0983be45889f73a1999ed25a247042811ed |

The private toolset lives under %TEMP%/imaging-a0-a6-20261128-154011/portableVS/VC/Tools/MSVC/14.38.33130. Its VC/Auxiliary points to the installed VS developer scripts. The first flat extraction compiled C++ but nvcc could not identify the host layout. Restoring the VS directory layout resolved that failure. Machine-specific reproduction commands are preserved as .cmd files in ignored evidence. For a managed installation select the VS 2022 v143 14.38 x64 component and use the standard developer prompt.

WSL had no pkg-config entries for OpenCV or Qt6Widgets. The task downloaded micromamba 2.10.0 from the official micro.mamba.pm endpoint and installed conda-forge packages under ~/.cache/imaging-a0-a6. The deps prefix includes libopencv 5.1.0 headless, qt6-main 6.12.1, Ninja 1.13.2 and GCC 16.2.0. A separate cuda-debug prefix includes cuda-nvcc 12.4.131 and cuda-gdb 12.4.127 for the historic kernel reproducer. Micromamba verifies package payloads against channel metadata. Explicit package manifests and bootstrap evidence are retained locally. The bootstrap archive SHA-256 9a97976244929bbae28fb1fae504e74a3e7e6d1932870e3a03321f01b7fbd07b matched the conda-forge linux-64/micromamba-2.10.0-0.tar.bz2 release metadata. WSL used CMake 3.28.3. The integrated CUDA build used system g++-13 and g++-12 as the nvcc host to avoid mixing compiler sysroots. No sudo was needed.

## Preflight outcomes

The small applications in tools/preflight are independently runnable. Configure with Ninja, Release, OpenCV_DIR and CMAKE_PREFIX_PATH, plus IMAGING_CUDA=ON and CMAKE_CUDA_ARCHITECTURES=89 for CUDA. Build with verbose output, then run ctest -V. See README.md for environment activation.

| Windows x64 probe | Configure | Compile | Link | Run |
| --- | --- | --- | --- | --- |
| C++ and Windows SDK query | PASS | PASS | PASS | PASS |
| OpenCV threshold of six pixels | PASS | PASS | PASS | PASS |
| Qt Widgets application and label | PASS | PASS | PASS | PASS |
| CUDA allocate, launch, synchronize, copy | PASS | PASS | PASS | PASS, readback 42 |

The native preflight log is evidence/smoke2.log. The local GPU and OS combination was tested directly. NVIDIA's archived 12.4 table predates Windows 11 25H2. See [CUDA 12.4 host support](https://docs.nvidia.com/cuda/archive/12.4.1/cuda-installation-guide-microsoft-windows/index.html), [Qt 6.10 Windows kits](https://doc.qt.io/qt-6.10/windows.html), [MSVC binary compatibility](https://learn.microsoft.com/en-us/cpp/porting/binary-compat-2015-2017), [Visual Studio discovery](https://github.com/microsoft/vswhere/wiki/Find-VC) and [driver reporting](https://docs.nvidia.com/deploy/nvidia-smi/index.html).
