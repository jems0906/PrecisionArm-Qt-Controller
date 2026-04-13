$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$appPath = Join-Path $projectRoot "build-ucrt64\precisionarm_app.exe"

if (-not (Test-Path $appPath)) {
    throw "Built app not found at $appPath. Run ./build.ps1 first."
}

$psi = New-Object System.Diagnostics.ProcessStartInfo
$psi.FileName = $appPath
$psi.WorkingDirectory = $projectRoot
$psi.UseShellExecute = $false
$psi.Environment["PATH"] = "C:\msys64\ucrt64\bin;" + [System.Environment]::GetEnvironmentVariable("PATH", "Process")
$psi.Environment["QT_PLUGIN_PATH"] = "C:\msys64\ucrt64\share\qt6\plugins"
$psi.Environment["QML2_IMPORT_PATH"] = "C:\msys64\ucrt64\share\qt6\qml"
$psi.Environment["QT_QUICK_CONTROLS_STYLE"] = "Basic"
$psi.Environment["QT3D_RENDERER"] = "opengl"

$proc = [System.Diagnostics.Process]::Start($psi)
if (-not $proc) {
    throw "Failed to launch precisionarm_app.exe"
}

Write-Host "PrecisionArm Qt Controller running with PID $($proc.Id)"
