# PrecisionArm Qt Controller

Qt/C++17 desktop simulator for a KUKA-style 6-DOF surgical robotic arm.

## Features

- Real-time 6-DOF arm visualization (Qt 3D scene embedded in QML)
- Manual jog control with per-joint sliders
- Inverse kinematics target solve for TCP position
- Pre-programmed surgical trajectories:
  - Needle insertion
  - Bone drilling spiral
- Waypoint recording and playback
- Waypoint dwell timing with interpolated playback
- Operator-tunable linear/angular motion step limits
- Emergency stop and safety interlocks
- Soft stop deceleration for controlled halt
- Cadaver lab simulation mode with obstacle-aware checks
- Live safety telemetry (minimum clearance + normalized safety score)
- Safety trend visualization for recent motion history
- Live motion telemetry (linear speed + acceleration)
- Live speed/acceleration trend charts in operator panel
- Configurable alarm thresholds for acceleration and clearance
- Procedure phase workflow (setup to verification)
- Phase-linked checklist prompts in procedure timeline
- Session JSON export/import (waypoints + procedure log)
- Unit tests for forward/inverse kinematics math (TDD-ready)

## Build

```powershell
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## MSYS2 One-Command Build/Test (Windows)

After MSYS2 UCRT64 dependencies are installed, run:

```powershell
./build.ps1
```

Optional flags:

```powershell
./build.ps1 -Clean
./build.ps1 -RunApp
```

`-RunApp` launches the desktop application as a detached Windows process with the required MSYS2 Qt runtime environment.

To launch the app directly without rebuilding:

```powershell
./run.ps1
```

## Package (Windows)

To create a redistributable Windows package folder and zip archive:

```powershell
./package.ps1
```

Optional flags:

```powershell
./package.ps1 -Clean
./package.ps1 -RunPackaged
```

Artifacts are written to the `dist` directory. The packaged app can be launched with `run-packaged.ps1` inside the package folder.

## Installer (Windows)

Create an installer executable (`.exe`) with Inno Setup:

```powershell
./installer.ps1
```

Optional flags:

```powershell
./installer.ps1 -Clean
./installer.ps1 -SkipPackage
```

## Prerequisites

- C++ toolchain (`cl`, `g++`, or equivalent)
- Qt 6 SDK with modules: Core, Gui, Qml, Quick, QuickControls2, 3DCore, 3DRender, 3DExtras

## Run

```powershell
./run.ps1
```
