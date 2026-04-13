param(
    [switch]$Clean,
    [switch]$RunPackaged
)

$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$buildScript = Join-Path $projectRoot "build.ps1"
$buildDir = Join-Path $projectRoot "build-ucrt64"
$appPath = Join-Path $buildDir "precisionarm_app.exe"
$distRoot = Join-Path $projectRoot "dist"
$packageName = "PrecisionArmQtController-win64"
$packageDir = Join-Path $distRoot $packageName
$zipPath = Join-Path $distRoot ($packageName + ".zip")
$windeployqt = "C:\msys64\ucrt64\bin\windeployqt.exe"
$qtBinDir = "C:\msys64\ucrt64\bin"
$qtQmlDir = "C:\msys64\ucrt64\share\qt6\qml"

if (-not (Test-Path $buildScript)) {
    throw "build.ps1 not found at $buildScript"
}

if (-not (Test-Path $windeployqt)) {
    throw "windeployqt not found at $windeployqt"
}

$runningInstances = Get-Process precisionarm_app -ErrorAction SilentlyContinue
if ($runningInstances) {
    Write-Host "Stopping running PrecisionArm app instance(s) for packaging..."
    $runningInstances | Stop-Process -Force
}

if ($Clean) {
    if (Test-Path $packageDir) {
        Remove-Item -Recurse -Force $packageDir
    }
    if (Test-Path $zipPath) {
        Remove-Item -Force $zipPath
    }
}

& $buildScript
if ($LASTEXITCODE -ne 0) {
    throw "Build script failed with exit code $LASTEXITCODE"
}

if (-not (Test-Path $appPath)) {
    throw "Built app not found at $appPath"
}

New-Item -ItemType Directory -Force -Path $distRoot | Out-Null
New-Item -ItemType Directory -Force -Path $packageDir | Out-Null

Copy-Item $appPath -Destination (Join-Path $packageDir "precisionarm_app.exe") -Force

$env:PATH = $qtBinDir + ";" + [System.Environment]::GetEnvironmentVariable("PATH", "Process")

& $windeployqt `
    --release `
    --dir $packageDir `
    (Join-Path $packageDir "precisionarm_app.exe")
if ($LASTEXITCODE -ne 0) {
    throw "windeployqt failed with exit code $LASTEXITCODE"
}

$qmlTargetDir = Join-Path $packageDir "qml"
New-Item -ItemType Directory -Force -Path $qmlTargetDir | Out-Null

$qmlModules = @(
    "QtQuick",
    "QtQuick\Controls",
    "QtQuick\Layouts",
    "QtQuick\Templates",
    "QtQuick\Scene3D",
    "Qt3D"
)

foreach ($module in $qmlModules) {
    $source = Join-Path $qtQmlDir $module
    $target = Join-Path $qmlTargetDir $module
    if (-not (Test-Path $source)) {
        throw "Required QML module not found: $source"
    }

    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $target) | Out-Null
    Copy-Item -Recurse -Force $source $target
}

$launcherPath = Join-Path $packageDir "run-packaged.ps1"
@'
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$psi = New-Object System.Diagnostics.ProcessStartInfo
$psi.FileName = Join-Path $root "precisionarm_app.exe"
$psi.WorkingDirectory = $root
$psi.UseShellExecute = $false
$psi.Environment["PATH"] = $root + ";" + [System.Environment]::GetEnvironmentVariable("PATH", "Process")
$psi.Environment["QML2_IMPORT_PATH"] = Join-Path $root "qml"
$psi.Environment["QT_QUICK_CONTROLS_STYLE"] = "Basic"
$psi.Environment["QT3D_RENDERER"] = "opengl"
$proc = [System.Diagnostics.Process]::Start($psi)
if (-not $proc) {
    throw "Failed to launch packaged precisionarm_app.exe"
}
Write-Host "PrecisionArm packaged app running with PID $($proc.Id)"
'@ | Set-Content -Path $launcherPath -Encoding ASCII

Copy-Item (Join-Path $projectRoot "README.md") -Destination (Join-Path $packageDir "README.md") -Force

if (Test-Path $zipPath) {
    Remove-Item -Force $zipPath
}
Compress-Archive -Path (Join-Path $packageDir "*") -DestinationPath $zipPath -Force

Write-Host "Package directory: $packageDir"
Write-Host "Package zip: $zipPath"

if ($RunPackaged) {
    & $launcherPath
}
