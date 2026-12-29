param(
    [switch]$Opt = $true,
    [string]$Out = ".\bloodcamg.exe",
    [switch]$Lto = $false,
    [string]$Cpu = "native"
)
$ErrorActionPreference = "Stop"

if (-not (Get-Command blood -ErrorAction SilentlyContinue)) {
    throw "Blood compiler ('blood') not found on PATH."
}

function Find-LatestDir([string]$Base, [string]$Filter = "*") {
    if (-not (Test-Path $Base)) { return $null }
    $dirs = Get-ChildItem -Path $Base -Directory -Filter $Filter -ErrorAction SilentlyContinue |
        Sort-Object { [version]($_.Name -replace '[^0-9.]', '0' -replace '^\.*|\.*$', '') } -Descending -ErrorAction SilentlyContinue
    if ($dirs -and $dirs.Count -gt 0) { return $dirs[0].FullName }
    $dirs = Get-ChildItem -Path $Base -Directory -Filter $Filter -ErrorAction SilentlyContinue | Sort-Object Name -Descending
    if ($dirs -and $dirs.Count -gt 0) { return $dirs[0].FullName }
    return $null
}

if (-not $env:LIB -or -not ($env:LIB -match "ucrt")) {
    $msvc = "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207"
    $sdk = "C:\Program Files (x86)\Windows Kits\10"
    $ver = "10.0.26100.0"
    if (-not (Test-Path $msvc)) {
        $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
        if (Test-Path $vswhere) {
            $vsPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath 2>$null
            if ($vsPath) {
                $cand = Find-LatestDir (Join-Path $vsPath "VC\Tools\MSVC")
                if ($cand) { $msvc = $cand }
            }
        }
    }
    if (-not (Test-Path "$sdk\Lib\$ver")) {
        $sdkVerDir = Find-LatestDir (Join-Path $sdk "Lib") "10.*"
        if ($sdkVerDir) { $ver = Split-Path $sdkVerDir -Leaf }
    }
    $env:LIB = "$msvc\lib\x64;$sdk\Lib\$ver\ucrt\x64;$sdk\Lib\$ver\um\x64"
    $env:INCLUDE = "$msvc\include;$sdk\Include\$ver\ucrt;$sdk\Include\$ver\um;$sdk\Include\$ver\shared"
    Write-Host "Using MSVC: $msvc | Windows SDK: $ver"
}

if ($Cpu) {
    $env:BLOOD_CPU = $Cpu
}

Push-Location $PSScriptRoot
try {
    $argsList = @("build", "bloodcamg.main", "-o", $Out)
    if ($Opt) {
        $argsList += @("--opt", "3")
    }
    if ($Lto) {
        $argsList += @("--lto", "thin")
    }
    Write-Host "Building BloodCAMG (CPU=$env:BLOOD_CPU, Opt=$Opt, Lto=$Lto)..." -ForegroundColor Cyan
    & blood @argsList
    if ($LASTEXITCODE -ne 0) {
        exit $LASTEXITCODE
    }
} finally {
    Pop-Location
}
Write-Host "Built $Out successfully!" -ForegroundColor Green
