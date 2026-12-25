<#
From the NeonDrive directory, use PowerShell with a C++17 g++ on PATH.
    .\Tests\run.ps1                       # All Tests/*.cpp (default)
    .\Tests\run.ps1 -Simulation -BuildApk # Run tests, build and verify the Android preview
    .\Tests\run.ps1 -VerifyApk            # Check an existing preview with Python 3.9+
    .\Tests\run.ps1 -Unreal               # Package UE only if its tools are installed

Switches can be combined. Test executables, logs and summary.txt go under
Preview/build/checks. Explicit build steps use their usual project output
locations. A failed check returns a nonzero exit code after the summary.
#>
[CmdletBinding()]
param(
    [switch]$Simulation,
    [switch]$BuildApk,
    [switch]$VerifyApk,
    [switch]$Unreal
)

$ErrorActionPreference = 'Stop'
if (-not ($BuildApk -or $VerifyApk -or $Unreal)) { $Simulation = $true }
$root = Split-Path -Parent $PSScriptRoot
$checks = Join-Path $root 'Preview/build/checks'
$null = New-Item -ItemType Directory -Path $checks -Force
$summary = Join-Path $checks 'summary.txt'
$results = [System.Collections.Generic.List[string]]::new()
$failed = [System.Collections.Generic.List[string]]::new()
$hostExe = (Get-Process -Id $PID).Path

function Invoke-NeonCommand([string]$Program, [string[]]$Arguments) {
    # Native stderr often contains warnings. Trust the process exit code.
    $exe = Get-Command -Name $Program -CommandType Application -ErrorAction Stop | Select-Object -First 1 -ExpandProperty Source
    $ErrorActionPreference = 'Continue'
    $PSNativeCommandUseErrorActionPreference = $false
    & $exe @Arguments 2>&1
    if ($LASTEXITCODE -ne 0) { throw "$Program exited with code $LASTEXITCODE" }
}

function Invoke-NeonCheck([string]$Name, [scriptblock]$Action) {
    $log = Join-Path $checks "$Name.log"
    $watch = [Diagnostics.Stopwatch]::StartNew()
    Write-Host "Running $Name"
    try {
        & $Action *> $log
        $status = 'PASS'
    } catch {
        $status = 'FAIL'
        $failed.Add($Name)
        Add-Content -LiteralPath $log -Value $_.Exception.Message
        Get-Content -LiteralPath $log -Tail 12 | Out-Host
    }
    $results.Add(('{0}  {1,-28} {2,7:N2} s' -f $status,$Name,$watch.Elapsed.TotalSeconds))
}

Push-Location -LiteralPath $root
try {
    if ($Simulation) {
        $suites = @(Get-ChildItem -LiteralPath $PSScriptRoot -File -Filter '*.cpp' | Sort-Object Name)
        if (!$suites.Count) { throw 'No C++ test sources found in Tests.' }
        foreach ($suite in $suites) {
            Invoke-NeonCheck $suite.BaseName {
                $binary = "Preview/build/checks/$($suite.BaseName).exe"
                Invoke-NeonCommand 'g++' @('-std=c++17','-O2','-pthread','-UNDEBUG',
                    '-ISource/NeonDrive','-IPreview',"Tests/$($suite.Name)",'-o',$binary)
                Invoke-NeonCommand (Join-Path $root $binary) @()
            }
        }
    }
    if ($BuildApk) {
        Invoke-NeonCheck 'BuildApk' {
            $savedReuse = $env:NEON_REUSE
            try {
                $env:NEON_REUSE = '0'
                Invoke-NeonCommand $hostExe @('-NoProfile','-NonInteractive','-File','Preview/build.ps1')
            } finally { $env:NEON_REUSE = $savedReuse }
        }
    }
    if (($VerifyApk -or $BuildApk) -and !$failed.Contains('BuildApk')) {
        Invoke-NeonCheck 'VerifyApk' { Invoke-NeonCommand 'python' @('-I','Tests/verify.py') }
    }
    if ($Unreal) {
        $engine = if ($env:UE_ROOT) { $env:UE_ROOT } else { 'C:\Program Files\Epic Games\UE_5.8' }
        if (!$env:UE_ROOT -and (Test-Path -LiteralPath "$env:USERPROFILE\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat")) {
            $engine = "$env:USERPROFILE\Epic Games\UE_5.8"
        }
        $tools = 'Engine/Build/BatchFiles/Build.bat','Engine/Build/BatchFiles/RunUAT.bat',
                 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
        if ($tools | Where-Object { !(Test-Path -LiteralPath (Join-Path $engine $_) -PathType Leaf) }) {
            $results.Add("SKIP  Unreal tools missing under $engine")
        } else {
            Invoke-NeonCheck 'Unreal' {
                Invoke-NeonCommand $hostExe @('-NoProfile','-NonInteractive','-File','Package-Android.ps1')
            }
        }
    }
} finally {
    Pop-Location
    $results.Add("Checks reported: $($results.Count). Failures: $($failed.Count).")
    $results | Set-Content -LiteralPath $summary -Encoding UTF8
    $results | Out-Host
    Write-Host "Logs in $checks"
}
if ($failed.Count) { throw "Failed checks: $($failed -join ', ')" }
