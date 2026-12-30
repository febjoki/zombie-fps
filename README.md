# ZombieSurvivalFPS v1.1.1 - Dark Village Blood Moon

C++17 + raylib 6.2, Windows and Linux source project.

## Features
- ESC is disabled as raylib's default window-exit key (`SetExitKey(KEY_NULL)`). During gameplay ESC opens Pause; ESC/Enter resumes. Quit requires the explicit Quit option and Y confirmation. Main-menu ESC opens a separate quit confirmation; N/ESC cancels.
- Procedural audio: continuous low ambient drone, weapon shot and zombie-hit damage cue. Audio is synthesized at startup; no external sound files required.
- Dark night sky with moon, stars and layered cloud silhouettes.
- Dense building blocks, a connected multi-road grid, narrow streets, abandoned vehicles and dim street lamps.
- Rolling ground elevation and distant rocky ridges.
- Zombies pursue the player's current position, with gait/arm sway, chase speed-up and close-range attacks.
- Player health/blood feedback: each zombie hit deals 25 health; four hits without healing are fatal.
- Continuous shooting; no reload.
- Survival, Endless and Mission modes.
- Before starting, use UP/DOWN to select the setting and LEFT/RIGHT to adjust:
  - Survival duration: 10 to 300 seconds in 10-second steps.
  - Mission target: 5 to 50 kills in 5-kill steps.
- F5 save / F9 load. Save format v3 stored in `savegame.dat`.

## Controls
- WASD move; Shift sprint; mouse aim; hold left mouse button to fire.
- ESC pause; ESC/Enter resume.
- Pause popup: F5 save, F9 load, M main menu, Q opens quit confirmation.
- Quit confirmation: Y quit, N or ESC cancel.
- Main menu: 1 Survival, 2 Endless, 3 Mission, F9 Load.

## Download and install Raylib 6.2

This project uses **Raylib 6.2**. Download the official Raylib 6.2 source package from:

- [Raylib 6.2 — official GitHub release](https://github.com/raysan5/raylib/releases/tag/6.2)
- [Raylib source repository](https://github.com/raysan5/raylib)

### Add Raylib to `third_party/raylib-6.2`

1. Download the Raylib **6.2 source code** from the official release page. Use the release archive (`Source code (zip)`) or clone the repository at tag `6.2`.
2. Extract the downloaded archive.
3. In the ZombieSurvivalFPS project root, create this folder structure:

   ```text
   ZombieSurvivalFPS/
   ├── CMakeLists.txt
   ├── README.md
   ├── src/
   ├── assets/
   └── third_party/
       └── raylib-6.2/
           ├── CMakeLists.txt
           ├── src/
           ├── projects/
           └── ...
   ```

4. Copy the **contents** of the extracted Raylib 6.2 source folder into `third_party/raylib-6.2`. Make sure `CMakeLists.txt` is directly inside `third_party/raylib-6.2`, not one folder deeper.
5. Configure and build the game using the commands below.

The expected path is:

```text
ZombieSurvivalFPS/third_party/raylib-6.2/CMakeLists.txt
```

**Important:** Do not leave the extracted directory nested one level too deep (for example, `third_party/raylib-6.2/raylib-6.2/CMakeLists.txt`). The project CMake file looks specifically for `third_party/raylib-6.2`.

### Alternative: clone Raylib directly with Git

Run these commands from the ZombieSurvivalFPS project root:

```bash
mkdir -p third_party
git clone --depth 1 --branch 6.2 https://github.com/raysan5/raylib.git third_party/raylib-6.2
```

On Windows PowerShell, the same Git command works after Git is installed:

```powershell
New-Item -ItemType Directory -Force third_party | Out-Null
git clone --depth 1 --branch 6.2 https://github.com/raysan5/raylib.git third_party/raylib-6.2
```

If you do not add the local folder, CMake can try to download Raylib 6.2 automatically through FetchContent, so an internet connection is required during configuration.


## Windows PowerShell build
Keep `third_party/raylib-6.2` in the project root.

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 4
.\build\ZombieSurvivalFPS.exe
```

If the build folder was configured with another generator/compiler:
```powershell
Remove-Item -Recurse -Force build
```

## Linux build
```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
./build/ZombieSurvivalFPS
```

## Prototype limitations
Zombie animation is procedural low-poly animation, not a rigged model. Pursuit is direct steering rather than full pathfinding, so zombies may still push into or clip around buildings. The terrain elevation is a light procedural approximation. Save/load uses one local save slot. This release needs a real build and gameplay test on the target Windows/Linux machines.


## v1.1.1 build fixes

- Added the missing Survival duration and Mission target fields to game state.
- Matched the game start function parameters to the menu selections.
- Corrected the Raylib 6.2 rounded-rectangle outline call.
- Made save/load use the same `ZSV3` format, including mode settings.
- CMake now uses local raylib 6.2 when present, otherwise fetches raylib 6.2 automatically.
