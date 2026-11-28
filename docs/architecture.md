# Processing and ownership

The CMake build links imaging_core to imaging_cpu and optionally imaging_cuda. The public processing header contains OpenCV types and C++17 types. CUDA language detection, toolkit declarations and device code are confined to the CUDA configuration. The runner reads a file, constructs a Request, calls process and writes only a successful result.

The GUI controller keeps an immutable original, a current processing image and an optional noise preview base. The view holds a separately owned QImage. File selection and URL drops share file decoding with the runner. Image MIME drops and Qt-only codecs use the Qt adapter. Reset and replacement invalidate old work and redisplay owned pixels. The saved image contains the displayed pixels without graphics-scene overlays.

The result carries the requested operation/backend, selected backend if one was selected, output and a typed error. An explicit CUDA request fails for unavailable hardware or unsupported algorithms. Auto can select CPU when no CUDA device is available. A launched operation that fails propagates its execution error. Output becomes visible only after successful execution and display conversion. CUDA failures are returned through a private nonthrowing device boundary. Per-call RAII handles partially initialized buffers. No CUDA symbols are exposed by CPU headers.

## Work scheduling

The GUI owns a Worker with a one-thread Qt pool, one active snapshot and one replaceable pending job. Imports, reset, close and newer submissions invalidate older generations. The worker invokes only the captured operation or plugin, then Qt delivers completion to the owner's event loop. A generation check precedes state publication. Cancellation drops a pending job and suppresses an obsolete active result. The worker finishes any launched device work and joins the pool during destruction. Callbacks do not own or dereference GUI objects from the pool thread.

## Instruments

The application discovers platform libraries using QLibrary::isLibrary and reads Qt metadata before instantiation. Built-in noise, vector and color adapters have distinct versioned IIDs and use the same service as the CLI. The earlier salt-and-pepper teaching module also builds against the custom interface and appears under More Instruments. The custom instrument contract declares its supported types, compatible application API version ("1"), backend, parameters and name. Optional Qt metadata "label" supplies its menu caption, with the class name as fallback. The host checks the IID, qobject_cast, format, operation, version and result dimensions at the relevant boundary. Discovery never retains a borrowed plugin pointer.

The worker loads a module for one invocation. It detaches a successful result and destroys plugin-owned temporaries before unloading on the same thread. Errors from plugin code are converted to host-owned diagnostics while the loader is live. Compile plugins with the canonical plugin_interface.h, compatible Qt/OpenCV and C++ runtime. Historical binaries with the shared unversioned IID require a rebuild. Installation places modules under bin/instruments by default. See [build instructions](../README.md) and [baseline entry-point inventory](dev/baseline.md).
