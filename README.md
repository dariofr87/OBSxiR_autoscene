# OBSxiR_autoscene

OBS Studio plugin that switches scenes based on what you are doing in iRacing.

## States

| State | Source (iRacing telemetry) |
|---|---|
| In car | `IsOnTrack` |
| In garage | `IsInGarage` |
| In replay | `IsReplayPlaying` |
| Practice | session type `Practice`, `Offline Testing`, `Warmup` |
| Qualifying | session type `Open Qualify`, `Lone Qualify`, ... |
| Race | session type `Race`, `Heat Race`, ... |
| In UI | the sim is not running (you are in the iRacing UI app) |

## Rules

Open **Tools → OBSxiR AutoScene**.

- Each row is a rule. Tick every state that must be active **at the same time**, then pick a scene.
  Example: `In car` + `Race` → "Race onboard", `In garage` + `Qualifying` → "Quali garage".
- When several rules match, the rule with the most ticked states wins. On a tie, the higher row wins.
- Scenes only change while an iRacing window (`iRacingSim64DX11.exe`, `iRacingUI.exe`, ...) has focus.
  A state change that happens while unfocused is applied when you focus iRacing again.
- A scene is switched only when the matching rule changes, so a manual scene change sticks until the iRacing state changes.
- The bottom line of the dialog shows the live iRacing state, focus, and the scene the rules pick.
- Rules are saved in the current scene collection.

## Build

Uses the official [obs-plugintemplate](https://github.com/obsproject/obs-plugintemplate) build system.

- Windows: push to GitHub; the `Push` workflow builds the plugin and uploads a Windows package as an artifact.
- Locally (Visual Studio 2022): `cmake --preset windows-x64` then `cmake --build --preset windows-x64`.

Install: copy `OBSxiR_autoscene.dll` to `C:\Program Files\obs-studio\obs-plugins\64bit\`
(or use the installer/zip from the workflow artifact).

## Tests

```bash
g++ -std=c++17 -Isrc tests/test_logic.cpp src/rules.cpp src/iracing.cpp -o test_logic && ./test_logic
```
