# Run in a task shell. All environment changes are process-local.
param(
    [Parameter(Mandatory)] [string] $OpenCVDir,
    [string] $QtRoot,
    [string] $PortableToolset,
    [string] $VCToolsVersion
)
$ErrorActionPreference = 'Stop'
$finder = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$vs = & $finder -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (!$vs) { throw 'An x64 Visual C++ toolset is required' }
$batch = Join-Path $vs 'VC/Auxiliary/Build/vcvars64.bat'
if ($VCToolsVersion -and $VCToolsVersion -notmatch '^\d+\.\d+(\.\d+)?$') { throw 'Invalid VC tools version' }
$argument = if ($VCToolsVersion) { "-vcvars_ver=$VCToolsVersion" } else { '' }
# vswhere supplies the installer-owned path. Import the activated environment.
$lines = & $env:ComSpec /d /c "call `"$batch`" $argument >nul && set"
if ($LASTEXITCODE) { throw 'vcvars64 failed' }
foreach ($line in $lines) {
    if ($line -match '^([^=]+)=(.*)$') { [Environment]::SetEnvironmentVariable($matches[1], $matches[2], 'Process') }
}
$env:IMAGING_LINKER = (Get-Command link.exe -CommandType Application | Select-Object -First 1).Source
$ninja = Join-Path $vs 'Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja'
if (Test-Path "$ninja/ninja.exe") { $env:Path = "$ninja;$env:Path" }
$env:OpenCV_DIR = (Resolve-Path -LiteralPath $OpenCVDir).Path
if (!(Test-Path "$env:OpenCV_DIR/OpenCVConfig.cmake")) { throw 'OpenCV_DIR must contain OpenCVConfig.cmake' }
$bin = Join-Path (Split-Path $env:OpenCV_DIR) bin
if (Test-Path $bin) { $env:Path = "$bin;$env:Path" }
if ($QtRoot) {
    $qt = (Resolve-Path -LiteralPath $QtRoot).Path
    if (!(Test-Path "$qt/lib/cmake/Qt6/Qt6Config.cmake")) { throw 'QtRoot must identify a Qt 6 MSVC kit' }
    $env:CMAKE_PREFIX_PATH = "$qt;$env:CMAKE_PREFIX_PATH"
    $env:Path = "$qt/bin;$env:Path"
}
if ($PortableToolset) {
    $vc = (Resolve-Path -LiteralPath $PortableToolset).Path
    if (!(Test-Path "$vc/bin/Hostx64/x64/cl.exe") -or !(Test-Path "$vc/include/vector")) {
        throw 'Expected the root of the verified portable x64 MSVC toolset'
    }
    $env:Path = "$vc/bin/Hostx64/x64;$env:Path"
    $env:INCLUDE = "$vc/include;$env:INCLUDE"
    $env:NVCC_PREPEND_FLAGS = "--use-local-env $env:NVCC_PREPEND_FLAGS"
}
Get-Command cl.exe, link.exe, rc.exe, cmake.exe, ninja.exe | Select-Object Name, Source
