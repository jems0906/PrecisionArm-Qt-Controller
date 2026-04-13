param(
    [switch]$Clean,
    [switch]$SkipPackage
)

$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$packageScript = Join-Path $projectRoot "package.ps1"
$issFile = Join-Path $projectRoot "installer.iss"
$outSetup = Join-Path $projectRoot "dist\PrecisionArmQtController-Setup.exe"

$innoCandidates = @(
    "$Env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe",
    "$Env:ProgramFiles(x86)\Inno Setup 6\ISCC.exe",
    "$Env:ProgramFiles\Inno Setup 6\ISCC.exe"
)

$iscc = $null
foreach ($candidate in $innoCandidates) {
    if (Test-Path $candidate) {
        $iscc = $candidate
        break
    }
}

if (-not $iscc) {
    throw "ISCC.exe not found. Install Inno Setup first."
}

if ($Clean -and (Test-Path $outSetup)) {
    Remove-Item -Force $outSetup
}

if (-not $SkipPackage) {
    & $packageScript -Clean:$Clean
    if ($LASTEXITCODE -ne 0) {
        throw "Packaging failed with exit code $LASTEXITCODE"
    }
}

& $iscc $issFile
if ($LASTEXITCODE -ne 0) {
    throw "Installer compilation failed with exit code $LASTEXITCODE"
}

if (-not (Test-Path $outSetup)) {
    throw "Expected installer not found at $outSetup"
}

Write-Host "Installer created: $outSetup"
