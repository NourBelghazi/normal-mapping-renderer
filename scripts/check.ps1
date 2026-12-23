# Runs every check and stops at the first failure.
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'build-env.ps1')

function Invoke-Step([string]$Name, [scriptblock]$Command) {
    Write-Host "== $Name"
    $global:LASTEXITCODE = 0
    $duration = Measure-Command { & $Command | Out-Host }
    if ($LASTEXITCODE -ne 0) { Write-Host "FAILED: $Name"; exit 1 }
    Write-Host ("   ok ({0:N1} s)" -f $duration.TotalSeconds)
}

function Assert-D3D12StaysInGpu {
    $leaks = Get-ChildItem src -Recurse -Include *.h, *.cpp |
        Where-Object { $_.FullName -notlike '*\src\gpu\*' } |
        Select-String -Pattern '#include\s*[<"](d3d|dxgi)'
    if ($leaks) { $leaks | Out-Host; $global:LASTEXITCODE = 1 }
}

# One clang-tidy process handles its files one by one, so the files are dealt out to several.
function Invoke-ClangTidy([string[]]$Files) {
    # Half the logical cores: each process needs several hundred MB of memory.
    $workerCount = [Math]::Min($Files.Count, [Math]::Max(1, [int]($env:NUMBER_OF_PROCESSORS / 2)))
    $workers = foreach ($worker in 0..($workerCount - 1)) {
        $share = for ($i = $worker; $i -lt $Files.Count; $i += $workerCount) { "`"$($Files[$i])`"" }
        $log = Join-Path (Resolve-Path build) "clang-tidy-$worker.log"
        $process = Start-Process clang-tidy -ArgumentList (@('-p', 'build/debug', '--quiet') + $share) `
            -NoNewWindow -PassThru -RedirectStandardOutput $log -RedirectStandardError "$log.err"
        $null = $process.Handle # Without this, Windows PowerShell loses the exit code.
        @{ Process = $process; Log = $log }
    }
    $failed = $false
    foreach ($worker in $workers) {
        $worker.Process.WaitForExit()
        if ($worker.Process.ExitCode -ne 0) {
            $failed = $true
            Get-Content $worker.Log, "$($worker.Log).err" | Out-Host
        }
    }
    $global:LASTEXITCODE = [int]$failed
}

Push-Location (Split-Path $PSScriptRoot)
try {
    $sources = (Get-ChildItem src, tests -Recurse -Include *.h, *.cpp).FullName
    $units = $sources | Where-Object { $_ -like '*.cpp' }

    Invoke-Step 'Only src/gpu includes D3D12' { Assert-D3D12StaysInGpu }
    Invoke-Step 'clang-format' { clang-format --dry-run --Werror $sources }
    Invoke-Step 'Configure' { cmake --preset debug --log-level=WARNING }
    Invoke-Step 'Build (/W4 /WX)' { cmake --build --preset debug }
    Invoke-Step 'Unit tests' { & build/debug/bin/renderer_tests.exe --test-suite-exclude=render }
    Invoke-Step 'Rendered images and D3D12 debug layer' {
        & build/debug/bin/renderer_tests.exe --test-suite=render
    }
    # Last, because it takes the longest.
    Invoke-Step 'clang-tidy' { Invoke-ClangTidy $units }
    Write-Host 'All checks passed.'
}
finally { Pop-Location }
