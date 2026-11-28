# Architecture repair decisions

Append dated decisions with the evidence that prompted them.

1. 2026-11-28, America/Mazatlan. Start from the advertised master head 45d13b7. The destination was empty, and Git confirmed the historical review and upstream head coincide. Clone directly and isolate the repairs on a local branch.
2. 2026-11-28. Reuse Qt 6.10.3, OpenCV 4.9, SDK 26100 and CUDA 12.4. Use a side-by-side MSVC 19.38 host for nvcc because the installed default 19.44 is outside the archived host table. A private catalog-verified extraction avoids machine-wide installs. The three host smoke programs and GPU kernel all ran.
3. 2026-11-28. Use a user-local conda-forge prefix on existing Ubuntu WSL2 for missing build dependencies and a separate CUDA-GDB prefix. The baseline kernel reproducer ran under the debugger on the laptop GPU.
4. 2026-11-28. Keep C++17, cv::Mat and explicit typed results. Link the optional CUDA backend privately from source with a typed, internal C++ boundary. Retire the exported void C ABI. The CPU and GPU each run the same VMF oracle comparisons.
5. 2026-11-28. Retain float transfers, per-call allocations, 8×8 blocks and the historical full selection sort in the CUDA baseline. Exact comparisons, fault injection and sanitizer checks establish a correctness baseline for a separate performance assignment.
6. 2026-11-28. Preserve the existing image UI and extract active image instruments into thin Qt modules backed by the shared core. Keep one active request and one replaceable pending snapshot. An active operation finishes before its buffers and module are released. Queued delivery checks the generation on the GUI thread.
7. 2026-11-28. Independent review identified a valid tall-image failure, white float endpoint rejection, raw image drop handling, gray-file normalization, mean-three tie ordering, custom backend reporting and snapshot allocation failures. Add regressions and preserve historical mean-three ordering separately from canonical VMF.
8. 2026-11-28. Rebuild the earlier salt-and-pepper teaching instrument on the canonical custom plugin interface. Its independent half-image sampling operation remains distinct from the adjustable noise preview. Both modules loaded and ran in Windows and Linux tests.
9. 2026-11-28. Keep original binaries, generated build products and replaced implementations available through the historical Git commit. CMake installs current source-built modules and canonical SDK headers. Tested a clean export, a private Windows installed application lifecycle and an installed Linux prefix.
