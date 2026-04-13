param(
    [switch]$Clean,
    [switch]$RunApp
)

$ErrorActionPreference = "Stop"

$projectRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$buildDir = Join-Path $projectRoot "build-ucrt64"
$msysBash = "C:\msys64\usr\bin\bash.exe"

if (-not (Test-Path $msysBash)) {
    throw "MSYS2 bash not found at $msysBash"
}

if ($Clean -and (Test-Path $buildDir)) {
    Remove-Item -Recurse -Force $buildDir
}

$configureCmd = "export PATH=/ucrt64/bin:`$PATH; cmake -S '/c/project/PrecisionArm Qt Controller' -B '/c/project/PrecisionArm Qt Controller/build-ucrt64' -G Ninja -DBUILD_TESTING=ON"
$buildCmd = "export PATH=/ucrt64/bin:`$PATH; cmake --build '/c/project/PrecisionArm Qt Controller/build-ucrt64' -j 4"
$testCmd = "export PATH=/ucrt64/bin:`$PATH; ctest --test-dir '/c/project/PrecisionArm Qt Controller/build-ucrt64' --output-on-failure"

Write-Host "[1/3] Configure..."
& $msysBash -lc $configureCmd
if ($LASTEXITCODE -ne 0) {
    throw "Configure failed with exit code $LASTEXITCODE"
}

Write-Host "[2/3] Build..."
& $msysBash -lc $buildCmd
if ($LASTEXITCODE -ne 0) {
    throw "Build failed with exit code $LASTEXITCODE"
}

Write-Host "[3/3] Test..."
& $msysBash -lc $testCmd
if ($LASTEXITCODE -ne 0) {
    throw "Tests failed with exit code $LASTEXITCODE"
}

if ($RunApp) {
    $appPath = Join-Path $buildDir "precisionarm_app.exe"
    if (-not (Test-Path $appPath)) {
        throw "Built app not found at $appPath"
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

    Write-Host "Launching app..."
    $proc = [System.Diagnostics.Process]::Start($psi)
    if (-not $proc) {
        throw "Failed to launch precisionarm_app.exe"
    }

    Write-Host "App running with PID $($proc.Id)"
}
