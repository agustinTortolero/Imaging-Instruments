# Characterization at 45d13b7

The original qmake release project was built in an external archive of master. From an x64 VS prompt with Qt, OpenCV and CUDA DLL directories on PATH, run qmake <archive>/Imaging_Instruments.pro CONFIG+=release, then nmake release. Compilation and linking succeeded. The post-link copy command referenced missing release DLLs and concatenated commands into invalid cmd syntax. NMAKE returned U1077. A first bootstrap command accidentally reset the activated PATH and qmake could not find cl. Activating Qt before vcvars corrected it. Only the disposable archive was exposed to the historical build-number write.

| Historical entry | Active implementation and known-bad observation |
| --- | --- |
| File menu / URL drop | Both menu widgets constructed QImage and emitted imageDropped. The separate controller.loadImage path used imread. Calling both controller entry points on RGB(202,21,9) stored [202,21,9] on drop and [9,21,202] from file. The difference was measured in an instrumented copy of the linked app. |
| Edge Detection / Binary / morphology | model.cpp produced Gray8 then controller converted via COLOR_BGR2RGB. OpenCV 4.9 accepted the Sobel output here and expanded it to three channels. No assertion was observed. |
| Filter, CPU | Controller used ImageFiltering::run_filter, from filtering_lib/vector_filtering_lib, via a shipped DLL. With a sentinel-filled float destination, the upper-left value stayed -1. The 3×3 scalar-repeated sample [0,10,20,30,40,105,106,107,108] produced center 30. Canonical VMF selects 40. |
| Filter, CUDA | run_gpu_filter allocated two float buffers. On a 5×5 constant 37, the historical kernel left border (0,0) and interior (1,1) at sentinel -1. Interior (2,2) was 37. With CUDA_VISIBLE_DEVICES=-1 the exported wrapper wrote to stderr, returned normally and left host output at -1. |
| Add Noise | Enhanced impulse_noise2 plugin applied per-pixel independent-channel salt/pepper. Ctrl+wheel preview and exit committed the result. The older impulse_noise teaching plugin used a different interface and had no active menu dispatch. |
| Color Enhancement | color_enhancement selected histAdaptive, equivalent to its clahe method. histEq existed but was absent from the menu. Both histogram diagnostic passes discarded their results. |
| Blur / DeBlur | model.cpp Gaussian 15×15 and 50-iteration clipped deconvolution. The controller mixed display channel conversion with current-image updates. |
| More Instruments / Reset / Save | DLL-only directory scan, duplicated IID across four types, temporary loader and raw retained instance. Reset used original bytes as RGB. Save used the QImage view. Format and lifetime risks here are static findings. |
| Other code | VectorFiltering's scalar median was separate from the active CPU filter. Two-image plugin wrapper was commented. Video player construction, stream pipeline and drawing activation were disconnected from the standard menus. No video pipeline is activated by this repair. |

## Reproducing the old CUDA defect

In the activated Windows CUDA environment run `& ./tools/reproduce-old-kernel.ps1` to extract, compile and execute the deterministic probe in a new temporary directory. For manual reproduction, extract the named commit with git archive. In plugins/filtering_lib_cuda/filtering_lib_cuda/filtering_lib_cuda.cu keep the device helpers and vmf_gpu through its closing brace, before the host run_gpu_filter definition. Compile the unchanged device portion with the small sentinel harness retained in evidence/old_kernel.cu, using nvcc -G -g -arch=sm_89. Launch one 8×8 block over a 5×5 image. Fill input with 37 and output with -1 before launch. The predicate required Row > 1 and Col > 1, so the first legal interior coordinate took no output path. The sentinel makes the missing write deterministic.

The Windows and WSL programs printed border=-1, firstInterior=-1, secondInterior=37. The WSL CUDA-GDB batch session selected block (0,0,0), thread (1,1,0), inspected Row=1 and Col=1, and continued to the same readback. See evidence/debug.log. The replacement writes copied border pixels and scores every interior candidate. The 3×3, odd ROI and tall-strip tests check the repaired paths.

Machine-local evidence includes the exact source extracts, harnesses, build commands, transcripts and failed build logs in docs/dev/evidence. Known-bad bytes are diagnostics only. The corrected independent scalar oracle, fixed-seed ROI, tiny, constant, ramp, edge, tie and impulse-noise cases live in tests.
