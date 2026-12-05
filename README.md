# RockstarBridge

**A lightweight launch bridge for Rockstar Games titles.**


![GitHub Release](https://img.shields.io/github/v/release/qw1zzr/RockstarBridge?label=Release&color=orange&link=https%3A%2F%2Fgithub.com%2Fqw1zzr%2FRockstarBridge%2Freleases%2Flatest)
![Static Badge](https://img.shields.io/badge/Language-C%2B%2B-red)
![Static Badge](https://img.shields.io/badge/OS-Windows-blue?link=%23%23Requirements)


RockstarBridge starts a game executable from a selected directory and remains active while the game process is running. It is intended for setups where a game is started through Rockstar Games Launcher or a separate executable, while another application such as Steam needs to track the running process.

## Features

- Launches an executable from a directory supplied at startup.
- Uses the selected directory as the process working directory.
- Waits for the configured game process to appear, then monitors it until it exits.
- Checks for an already-running process with the configured executable name before starting another copy.
- Can automatically detect a standard GTA V Enhanced installation when launched without custom arguments.
- Removes selected Steam-related environment variables from its own process environment before launching the game.

Custom launch mode can be tried with other Rockstar Games Launcher titles, but compatibility is not guaranteed. Games may use different launcher processes, bootstrap executables, or process names.

## Fixing the Steam Client error

When you add `PlayGTAV.exe` from the original Rockstar Games Launcher or Epic Games installation to Steam as a non-Steam game, starting it may result in a **Steam Client error**.

RockstarBridge provides an alternative launch method for this setup:

1. Place `RockstarBridge.exe` somewhere convenient, for example in your Documents folder.
2. In Steam, add `RockstarBridge.exe` as the non-Steam game's executable instead of `PlayGTAV.exe`.
3. Configure the launch arguments if needed, following the instructions below.

This allows Steam to track the game through RockstarBridge instead of launching `PlayGTAV.exe` directly.

## Usage

### Custom game directory

```text
RockstarBridge.exe --launch "D:\Games\MyRockstarGame" --exe Game.exe
```

- `--launch` specifies the directory containing the game executable.
- `--exe` specifies the executable file name only, not its full path.
- Both arguments are required for custom launch mode.
- The executable must be located directly inside the directory specified by `--launch`.

### Steam launch options

Set `RockstarBridge.exe` as the game's executable in Steam, then place the custom arguments in the game's Launch Options, For example if you want add GTA V Legacy:

```text
--launch "C:\Program Files\Rockstar Games\Grand Theft Auto V" --exe PlayGTAV.exe
```

RockstarBridge does not modify Steam settings automatically. The exact setup depends on how the game is configured in the Steam library.

### Automatic GTA V Enhanced detection

When started without arguments, RockstarBridge searches for a standard GTA V Enhanced installation. If it finds `PlayGTAV.exe`, it starts it and monitors the GTA V Enhanced game processes.

## Steam library artwork

The repository includes an `images` folder with artwork for customizing the game's page in the Steam client:

| File | Purpose | Recommended dimensions |
|---|---|---:|
| `main_icon.png` | Small game icon in the library | 256 x 256 |
| `main_image.jpg` | Main library image | 600 × 900 |
| `big_picture.png` | Wide artwork for Big Picture and recent games | 920 × 430 |
| `logo.png` | Game logo on the main library page | 1280 × 720 |
| `background.jpg` | Background on the main library page | 3840 × 1240 |

These images are optional and are not required for RockstarBridge to work.

Example of how the artwork looks when applied in the Steam library:

![Steam library artwork example](images/example.png)

## How it works

1. Checks the selected directory and executable.
2. Checks whether a process with the configured executable name is already running.
3. Starts the executable with the selected directory as its working directory.
4. Waits up to 180 seconds for the monitored process to appear.
5. Checks the process approximately once per second and exits after it is no longer running.

Process tracking is based on the executable name rather than its full path. A different process with the same name may therefore be mistaken for the game.

## Requirements

- Windows 10 or later, 64-bit.
- A game executable that can be started directly from its installation directory.
- For building from source: Visual Studio with the Desktop development with C++ workload, a compatible Windows SDK, and a C++ toolset.

## Limitations

- Steam game-closing integration is not implemented.
- RockstarBridge monitors the game process; it does not terminate the game.
- If the monitored process does not appear within 180 seconds, RockstarBridge exits.
- Automatic detection currently targets GTA V Enhanced. Other titles can only be tested through custom launch mode.
