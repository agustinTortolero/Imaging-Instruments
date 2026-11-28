# Image and algorithm contracts

Request inputs are nonempty two-dimensional Gray8 (CV_8UC1) or BGR8 (CV_8UC3). Dimensions are positive signed integers. Row stride is in bytes and may exceed row width. A request reads the visible rectangle only. Padding and pixels outside an ROI are excluded. Callers keep the backing storage valid and immutable through the synchronous call. Successful results own storage independent of the input. The worker takes an owned snapshot before dispatch.

| Operation | Input → output | Definition |
| --- | --- | --- |
| vmf_l1_3x3 | BGR8 → BGR8 | At every interior pixel, score each of nine row-major candidates by the sum of its three-channel L1 distances to all nine. Select the first minimum. Copy the full one-pixel border. Copy images narrower or shorter than three unchanged. |
| mean_three_l1_3x3 | BGR8 → BGR8 | Historical CPU mean of the three lowest-scoring candidates, with original selection-sort swaps and OpenCV rounding to bytes. Same initialized border. |
| sobel | Gray8/BGR8 → Gray8 | Convert BGR to gray, take signed 16-bit x/y 3×3 derivatives, saturating absolute byte conversion, then 0.5/0.5 weighted sum. Reflected OpenCV default border. |
| threshold | Gray8/BGR8 → Gray8 | BGR to gray when needed. Output 255 only for values strictly greater than threshold, otherwise zero. Default 128, accepted 0–255. |
| hist_equalize / clahe | Gray8/BGR8 → same format | For BGR apply equalization to HSV V and convert back to BGR. For Gray8 equalize directly. CLAHE uses clip limit 2 and 8×8 tiles. No discarded diagnostic histograms. |
| blur / deblur | Gray8/BGR8 → same format | Gaussian 15×15, inferred sigma. Deblur preserves the 50-step clipped update, 9×9 sigma-2 PSF, initial estimate equal to input, denominator epsilon 1e-6, ratio capped at 5, replicate update border and estimates clipped to [0,1]. |
| erode / dilate / open / close | Gray8/BGR8 → Gray8 | Rectangular element of side 2r+1. Default radius 3, allowed 0–127. OpenCV morphology default border. |
| impulse_noise | Gray8/BGR8 → same format | Select pixels with the requested density [0,1]. At a selected pixel each channel independently becomes 0 or 255. mt19937 with explicit seed for reproducibility. The UI selects a seed for each preview. |

The scalar oracle in tests/core_tests.cpp reads candidate coordinates directly. The practical CPU version caches a fixed nine-pixel window, accumulates integer channel differences in int and optionally distributes rows through OpenMP. The maximum score is 6120. The CUDA baseline transfers contiguous three-channel floats in [0,255] and keeps exact integer-valued L1 scores. Each call allocates its own two device buffers, uses 8×8 blocks, performs the full selection sort, synchronizes, and converts the result back to BGR8. Tall images are launched in groups of block rows within the device grid limit.

Deblur uses one or three normalized float channels in [0,1], returning bytes with scale 255. The Qt display adapter also accepts explicitly normalized finite 32-bit float Gray/BGR and rejects values outside [0,1]. File import uses owned byte images, drops alpha and rounds unsigned 16-bit channels with scale 1/257. Raw QImage imports convert to Grayscale8 or BGR888. Display objects own copied pixels and never become processing inputs implicitly.
