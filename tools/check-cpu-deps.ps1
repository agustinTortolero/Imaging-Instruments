param([Parameter(Mandatory)] [string] $BinDir)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath $BinDir).Path
$queue = [Collections.Generic.Queue[string]]::new()
$seen = [Collections.Generic.HashSet[string]]::new([StringComparer]::OrdinalIgnoreCase)
foreach ($file in Get-ChildItem $root -Recurse -File -Include *.exe,*.dll) { $queue.Enqueue($file.FullName) }
if (!$queue.Count) { throw "No PE files under $root" }
$dirs = @($root) + ($env:Path -split ';' | Where-Object { $_ })
while ($queue.Count) {
    $path = $queue.Dequeue()
    if (!$seen.Add($path)) { continue }
    $imports = & dumpbin.exe /nologo /dependents $path
    if ($LASTEXITCODE) { throw "dumpbin failed on $path" }
    foreach ($line in $imports) {
        if ($line -notmatch '^\s+([\w.+-]+\.dll)\s*$') { continue }
        $dll = $matches[1]
        Write-Output "$(Split-Path $path -Leaf) -> $dll"
        if ($dll -match '^(nv(cu|rtc)|cu(da|blas|fft|rand|solver|sparse))') { throw "CUDA dependency $dll" }
        if ($dll -match '^(api-ms-|ext-ms-)' -or (Test-Path -LiteralPath "$env:SystemRoot/System32/$dll")) { continue }
        $found = $false
        foreach ($dir in (@((Split-Path $path)) + $dirs)) {
            $candidate = Join-Path $dir $dll
            if (Test-Path -LiteralPath $candidate -PathType Leaf) {
                $queue.Enqueue([IO.Path]::GetFullPath($candidate))
                $found = $true
                break
            }
        }
        if (!$found) { throw "Cannot resolve $dll imported by $path" }
    }
}
Write-Output "PASS. Inspected $($seen.Count) non-system images under this runtime configuration."
