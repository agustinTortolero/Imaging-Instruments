# Run in the activated CUDA host environment from README.md.
param([string] $Architecture = '89')
$ErrorActionPreference = 'Stop'
if ($Architecture -notmatch '^\d+$') { throw 'Supply a numeric CUDA architecture' }
$repo = Split-Path $PSScriptRoot
$revision = '45d13b703c2ff17bf4d5cf2d5525f62f188e894e'
$prefix = 'plugins/filtering_lib_cuda/filtering_lib_cuda/filtering_lib_cuda'
$work = Join-Path ([IO.Path]::GetTempPath()) ("imaging-old-vmf-" + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $work | Out-Null
$original = (& git -C $repo show "${revision}:$prefix.cu") -join [char]10
if ($LASTEXITCODE) { throw 'Historical CUDA source is unavailable' }
$header = (& git -C $repo show "${revision}:$prefix.cuh") -join [char]10
if ($LASTEXITCODE) { throw 'Historical CUDA header is unavailable' }
$cut = $original.IndexOf('DELLEXPORT void run_gpu_filter')
if ($cut -lt 0) { throw 'Unexpected baseline wrapper' }
$harness = @'
#include <cstdio>
struct DeviceBuffer {
    float *data = nullptr;
    ~DeviceBuffer() { if (data) cudaFree(data); }
};
int main() {
    constexpr int size = 5 * 5 * 3;
    float input[size], output[size];
    for (int i = 0; i < size; ++i) { input[i] = 37; output[i] = -1; }
    DeviceBuffer src, dst;
    if (cudaMalloc(&src.data, sizeof(input)) || cudaMalloc(&dst.data, sizeof(output))) return 2;
    if (cudaMemcpy(src.data,input,sizeof(input),cudaMemcpyHostToDevice) ||
        cudaMemcpy(dst.data,output,sizeof(output),cudaMemcpyHostToDevice)) return 2;
    vmf_gpu<<<1,dim3(8,8)>>>(dst.data,src.data,5,5);
    if (cudaDeviceSynchronize() || cudaMemcpy(output,dst.data,sizeof(output),cudaMemcpyDeviceToHost)) return 2;
    std::printf("Known-bad values at (0,0), (1,1), (2,2): %g %g %g\n",output[0],output[18],output[36]);
    return output[0] == -1 && output[18] == -1 && output[36] == 37 ? 0 : 1;
}
'@
[IO.File]::WriteAllText("$work/filtering_lib_cuda.cuh",$header)
[IO.File]::WriteAllText("$work/old.cu",$original.Substring(0,$cut) + $harness)
Push-Location $work
try {
    & nvcc "-arch=sm_$Architecture" -G -o old.exe old.cu
    if ($LASTEXITCODE) { throw "nvcc failed in $work" }
    & ./old.exe
    if ($LASTEXITCODE) { throw "Expected diagnostic was not reproduced in $work" }
    Write-Output "Known-bad baseline reproduced. Sources and debug binary: $work"
} finally { Pop-Location }
