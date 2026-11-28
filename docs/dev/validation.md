# Architecture validation

The publication review reused the A0–A6 build and runtime evidence. The core and CUDA sources tested at `6b01a67` are identical at the Qt integration commit `5d1bedf`. Counts are CTest groups. Windows and WSL2 exercised the same RTX 4060 Laptop GPU (SM 89).

| Reused configuration | Native Windows x64 | Ubuntu 24.04 WSL2 x86-64 |
| --- | --- | --- |
| Release CPU, headless | 3/3 | 3/3 |
| Release CPU, Qt | 4/4 | 4/4 |
| Debug CPU, Qt | 4/4 | — |
| Release CUDA, headless | 5/5 | — |
| Release CUDA, Qt | 6/6 | 6/6 |

**CTest and application paths.** Windows Release Qt runs used `ctest --preset gui --output-on-failure` and `ctest --preset cuda --output-on-failure`. Separate headless and Debug builds used `ctest --test-dir <build> --output-on-failure`. Windows native Qt events exercised the Filter menu and compared its pixels with CLI output. The installed window closed with exit code 0. WSL2 ran CTest in the `gate-cpu`, `gui` and `cuda-system-host` build directories and exercised the installed CPU plugins with `QT_QPA_PLATFORM=offscreen`. See the [build and activation commands](../../README.md).

**Backend checks.** On Windows, `tools/check-cpu-deps.ps1 -BinDir <bin>` walked imports for three non-system images in the headless build and twelve in the GUI build. On WSL2, `ldd "$D/install/bin/Imaging_Instruments"` and `ldd "$D/gate-cpu/bin/imaging-run"` checked the CPU executables. Neither platform showed a CUDA dependency. Explicit CPU and CUDA VMF tests matched the independent scalar oracle pixel for pixel on deterministic fixtures, including non-contiguous input. Tests also covered first-winner ties, copied borders, unavailable devices and a failed second GPU allocation.

**Windows Compute Sanitizer 2024.1.1.** These commands use the staged CUDA headless build's `bin` directory as `$bin`. Both memcheck runs reported zero bytes leaked. All three commands reported zero errors. The final command disables API-error reporting only for the deliberate allocation failure. The corresponding CTest checks the typed failure and empty output.

```powershell
compute-sanitizer --tool memcheck --leak-check full --error-exitcode 9 "$bin/core-tests.exe" cuda
compute-sanitizer --tool initcheck --error-exitcode 9 "$bin/core-tests.exe" cuda
compute-sanitizer --tool memcheck --report-api-errors no --leak-check full --error-exitcode 9 "$bin/cuda-fault-test.exe"
```

**Historical CUDA-GDB session.** On WSL2, thread (1,1) in the old kernel skipped the first interior pixel. For input 37, the border and first interior stayed at the sentinel −1, while the second interior read 37. The [baseline record](baseline.md) describes the probe. The [architecture report](architecture-repair-report.md) records all seven independent review findings, their fixes and their checks.

**Publication checks.** The documentation review compared these claims with retained logs, test assertions and Git revisions. It also inspected the outgoing objects and checked documentation links. The pull request's GitHub Actions checks report hosted CPU and Qt results for its published revision. GPU results above come from the local milestone.

Original commands and transcripts remain in the ignored `docs/dev/evidence/` directory. The [test matrix](architecture-repair-report.md) names the individual evidence files, including `verified-linux.log`, `final-sanitizers.log` and `debug.log`.
