# Architecture repair verification

**Gate outcome: PASS on Windows x64 and Ubuntu WSL2 x86_64.** Both systems ran the repaired VMF on the laptop RTX 4060 and matched the independent CPU oracle exactly. Native Windows Qt menu execution matched the headless PNG output. All reviewed findings were fixed and rechecked.

Work started on 2026-11-28 at approximately 15:40 America/Mazatlan. The local branch is refactor/architecture-foundation. Upstream master and the starting checkout were 45d13b703c2ff17bf4d5cf2d5525f62f188e894e. Local milestones are 2806aa8 (baseline/preflight), 6b01a67 (core, runner, CPU/CUDA) and 5d1bedf (GUI, plugins, worker, presets and CI). The documentation commit containing this report follows the tested implementation. Run git log -1 and git status --short --branch for the handoff revision and worktree.

For the publication-stage evidence review and reproducible commands, see the [validation summary](validation.md).

## Acceptance evidence

| Package | Result | Implementation and verification |
| --- | --- | --- |
| A0 | PASS | [Environment](environment.md), [baseline](baseline.md), tools/preflight, tools/reproduce-old-kernel.ps1 and tests/core_tests.cpp. Verified clone and toolchain, executed deterministic fixtures, distinguished actual menu routes from the separate controller load method, reproduced old color, channel, selection, border and no-device behavior. Original deployment failed after link. |
| A1 | PASS | CMakeLists.txt, CMakePresets.json, cmake/gui.cmake and .github/workflows/cpu.yml. Verified independent CPU headless, CPU GUI, CUDA headless and CUDA GUI configurations. Removed superseded build products, duplicate headers, qmake implementation settings and driver-stub deployment from the active branch. Clean staged-source exports built without any of the former repository-owned binaries. Installed the source-built GUI, runner and modules in private prefixes on both systems. |
| A2 | PASS | src/processing.*, image_io.*, src/qt/images.*, controller.cpp and runner.cpp. The file action, URL drop, raw QImage drop, 16-bit PNG import, Gray8 display, alpha discard policy and finite normalized float contract have defined boundaries. Tests exercise file/drop equality, grayscale chains, retained state after failure and GUI/CLI byte equality. Invalid-input, unavailable-backend and execution failures carry distinct status. |
| A3 | PASS | src/cpu.cpp, tests/core_tests.cpp and [algorithm contracts](../algorithms.md). Tested canonical first-winner ties, historical mean-three ties, copied borders and tiny images. Compared scalar, practical CPU/OpenMP and GPU on deterministic images. Padded and ROI inputs, isolated ROI results, a 65×65 threaded case, thresholds, edges, noise, gray/color histogram operations and morphology were exercised. |
| A4 | PASS | plugin_interface.h, plugins/builtin, plugins/impulse_noise, src/qt/instruments.* and tests/test_instrument.cpp. Four source-built modules. CPU and CUDA builds discovered native libraries. Tests exercised correct dispatch, absent file, wrong IID, incompatible version, unsupported format/backend and thrown plugin error. An aliased output survived unload. During an active plugin call, worker destruction waited for completion and the fixture recorded unload. |
| A5 | PASS | src/cuda_backend.cpp, src/cuda_vmf.cu and tests/fault_test.cpp. Explicit GPU requests matched the oracle on SM 89. An image spanning the device's block-row limit passed. Hidden devices returned an unavailable result. A separate test binary forced a real failure on the second allocation and returned an execution error with empty output. A0's historical defect was inspected with CUDA-GDB. Memcheck, initcheck and partial-allocation cleanup checks passed. |
| A6 | PASS | src/qt/worker.*, controller.cpp, image_view.cpp and tests/qt_tests.cpp. Exercised one active plus one latest pending request, immutable snapshots, event-loop heartbeat during work, cancellation, stale completion, replacement/reset, noise previews, typed failure delivery and worker destruction during execution. Native Windows tests dispatched real Qt drag/drop and context-menu events. The Filter action and standalone runner agreed byte-for-byte. |

## Build and test matrix

All counts below are CTest groups. Each group contains multiple assertions. The CPU cases ran with Qt and CUDA disabled in the headless preset. Windows CPU configurations used an unusable CUDACXX and disabled CUDA package discovery. The Release GUI/runner imports were followed through non-system DLLs with tools/check-cpu-deps.ps1. Linux ldd was captured for the installed CPU GUI and clean CPU runner. Neither inspection found a CUDA dependency. The runner printed actual=cpu or actual=cuda as appropriate.

| System | Configuration | Result | Local evidence under docs/dev/evidence |
| --- | --- | --- | --- |
| Windows | Independent C++, OpenCV, Qt Widgets, CUDA smoke executables | PASS 4/4 | smoke2.log, device readback 42 |
| Windows | Clean Release CPU headless | PASS 3/3 | clean-cpu.log, cpu-imports.txt |
| Windows | Release CPU GUI, four plugins, real runner | PASS 4/4 and native window test | verified-native-cpu.log, windows-gui-ctest.log, gui-imports.txt |
| Windows | Clean Debug CPU GUI | PASS 4/4 | verified-debug.log includes opencv_world490d.dll and Qt6Widgetsd.dll imports |
| Windows | CUDA Release headless | PASS 5/5 | staged-gpu.log from core milestone 6b01a67. Core and device implementations are identical at the GUI milestone. |
| Windows | CUDA Release GUI, installed runner/plugins | PASS 6/6 and native window test | verified-native-gpu.log, windows-cuda-ctest.log, installed-lifecycle.txt |
| Windows | Compute Sanitizer 2024.1.1 | PASS, zero errors and zero leaked bytes in memcheck | final-sanitizers.log. Normal numerical runs enable API reporting. The intentional allocation failure uses --report-api-errors no for its separate cleanup inspection. |
| Ubuntu WSL2 | Clean Release CPU headless | PASS 3/3 | verified-linux.log, linux-gate-cpu-ctest.log |
| Ubuntu WSL2 | Release CPU GUI, build/install module discovery | PASS 4/4 and installed-prefix integration | verified-linux.log, linux-gui-ctest.log |
| Ubuntu WSL2 | Release CUDA GUI on the same RTX 4060 | PASS 6/6 | linux-cuda-system-host-ctest.log and verified-linux.log |
| Ubuntu WSL2 | Historical kernel CUDA-GDB session | PASS | debug.log, row 1 and column 1, sentinel readback |

Use [the README](../../README.md) for exact preset commands. Windows Release outputs are in the sibling imaging-build/{cpu,gui,cuda}/bin directories. The private Windows installation, extra builds, installers and compiled debugging probes are under the bootstrap cache named in environment.md. The Linux cache is ~/.cache/imaging-a0-a6. Ignored evidence includes build commands, test logs, package manifests, import inspections, failures and the staged diffs. No installer, dependency cache or machine-local transcript is committed.

## Independent review and disposition

An independent agent reviewed contracts, ownership, optional builds, plugin compatibility and CUDA paths read-only. The reviewer rechecked the fixes and confirmed all findings resolved.

| Finding | Fix and check |
| --- | --- |
| Fixed grid rejected valid tall or narrow images | Launch successive groups of block rows. Test both 524289×1 and 524289×3 (rows × columns) on the GPU. |
| Raw image MIME drops could be accepted and ignored | Both image windows handle QImage payloads and file URLs. Send real QDragEnterEvent/QDropEvent pairs. |
| Floating-point white at 1.0 could fail a float-rounded exclusive bound | Use the next representable float above 1. Test 0, 0.5, 1, out-of-range and NaN across one and three channels. |
| Custom plugins were labeled VMF/CPU irrespective of identity | Carry custom name and declared actual backend. Reject incompatible explicit requests. Exercise a real module and a fixture. |
| Mean-three tied candidates moved differently from historical selection sort | Preserve original swaps. Regression window [3,5,1;5,1,2;7,9,4] produces center 5. |
| GUI accepted 16-bit files while runner rejected them | Share decoding and normalized unsigned-16 conversion. Test a three-value 16-bit PNG through the GUI and CLI. |
| Snapshot, import/reset or preview-base allocation could escape a GUI callback | Queue snapshot failure, guard import/reset before publication, and retain immutable preview-base storage. Exercise worker error delivery, stale state, density-1/density-0 previews and shutdown. The allocation exception guards were also inspected directly. |

## Recovery and scope

- The first qmake invocation lost the developer PATH during command expansion. Reordered environment activation. The historical build then reached its genuine malformed post-link copy. Kept both results. A diagnostic entry point and redirected log file in a disposable source copy allowed controller characterization.
- A flat portable VC layout failed nvcc host identification. Restored the normal VS tree shape and genuine auxiliary scripts. The same 19.38 compiler then configured, compiled, linked and ran the kernel.
- An initial WSL bootstrap command lost shell variables at the PowerShell/WSL boundary. File-backed shell scripts resolved quoting. Micromamba package resolution and hash manifests are retained.
- The historical sanitizer invocation returned after its batch-file version command. Reran the actual tools using call and verified each error summary. The installed GUI's first hidden-window probe selected a helper HWND. The corrected probe selected the application title, sent WM_CLOSE and recorded exit 0.
- Removing transitive GUI includes exposed a missing QPushButton include. Qt 6.12 also required an explicit QPoint for a test event. Corrected and rebuilt. One Windows source write was blocked by an in-flight compile. Reconciled the header and rebuilt the complete configuration after edits finished.
- The first Linux CUDA application link mixed two user-prefix compiler sysroots and could not resolve libm. Selected system GCC 13 for C++, system GCC 12 for nvcc and the dependency prefix for shared libraries. Full build, numerical tests and plugin tests passed.
- At the local A0–A6 gate, hosted CI, publication, release, Nsight VSE interaction and B-series measurements had not run. Native Windows interaction, Linux offscreen integration and the real CUDA-GDB session are recorded separately. External Qt/OpenCV runtimes are required by the development installation. There are no outstanding A0–A6 acceptance criteria on the tested configurations.

Total authorization was eight elapsed hours at zero additional cost, with 45 minutes reserved for validation and handoff. At the 16:12 America/Mazatlan handoff, approximately 32 minutes had elapsed and 7 hours 28 minutes remained. DevPlan was updated and read back: all 40 original A0–A6 items and all six parent gate checks were checked. The readback is in evidence/notion-readback.txt. Performance entries remain open. Owner review was the next action at that local handoff.
