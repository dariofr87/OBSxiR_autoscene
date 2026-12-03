# OBSxiR_autoscene

OBS Studio plugin that switches scenes based on what you are doing in iRacing.

## Install (step by step)

1. Close OBS.
2. Open https://github.com/dariofr87/OBSxiR_autoscene/releases/latest
3. Under **Assets**, click `OBSxiR_autoscene-<version>-windows-x64-installer.exe` to download it.
4. Run the downloaded file.
   - Windows may show "Windows protected your PC", because the installer is not code-signed.
     Click **More info**, then **Run anyway**.
   - Allow it to make changes (it installs to `C:\ProgramData\obs-studio\plugins\OBSxiR_autoscene`).
5. Click through the installer and finish.
6. Start OBS. Open the **Tools** menu. You should see **OBSxiR AutoScene**.

To uninstall: Windows Settings → Apps → "OBSxiR AutoScene (OBS plugin)" → Uninstall.

## Set up your rules

1. Make the OBS scenes you want first (for example "Onboard", "Garage", "Replay", "Menu").
2. Open **Tools → OBSxiR AutoScene**.
3. Click **Add rule**. Tick the iRacing states that must all be true at once. Pick a scene in the **Scene** column.
4. Add more rules the same way. Click **OK** to save.
5. Switch to iRacing. The line at the bottom of the window shows what the plugin sees. Use it to check your rules.

Example set:

| In car | In garage | In replay | Practice | Qualifying | Race | In UI | Scene |
|---|---|---|---|---|---|---|---|
| ✔ | | | | | | | Onboard |
| ✔ | | | | | ✔ | | Race onboard |
| | ✔ | | | | | | Garage |
| | | ✔ | | | | | Replay |
| | | | | | | ✔ | Menu |

In a race, "Race onboard" beats "Onboard" because it has more ticks.

## States

| State | When it is active |
|---|---|
| In car | iRacing sim window focused and you are in the car (`IsOnTrack`) |
| In garage | iRacing sim window focused and the garage is open (`IsInGarage`) |
| In replay | iRacing sim window focused and a replay is playing (`IsReplayPlaying`) |
| Practice | current session is `Practice`, `Offline Testing` or `Warmup` |
| Qualifying | current session is `Open Qualify`, `Lone Qualify`, ... |
| Race | current session is `Race`, `Heat Race`, ... |
| In UI | the iRacing UI app window is focused, also while the sim is running |

While the iRacing UI is focused, the session states (Practice, Qualifying, Race) stay active.
So `In UI` + `Race` works: "looking at the UI during a race".
In car, In garage and In replay are only active while the sim window is focused.

## How switching works

- When several rules match, the rule with the most ticked states wins. On a tie, the higher row wins.
- Scenes only change while an iRacing window (sim or UI) has focus.
  A change that happens while you are in another app is applied when you click back into iRacing.
- A scene is switched only when the winning rule changes. If you change scene by hand, it stays until the iRacing state changes.
- Rules are saved in the current OBS scene collection.
- In Studio Mode, OBS puts the scene in Preview, not Program.

## Next race overlay

In an official race's practice and qualifying, iRacing already sends the race that follows.
The plugin can show it as `Next Race - [logo] - Formula Vee - starts in 12:34`.

1. In your scene, add a **Text** source with the fixed text `Next Race -`.
2. Add an **Image** source named exactly `iR Series Logo`.
3. Add a **Text** source named exactly `iR Next Race`.
4. Line them up left to right.

The plugin fills `iR Next Race` with `<series name> - starts in <time>`, and points `iR Series Logo` at the series logo.
Both go blank when no race follows (in the race itself, in a standalone practice, or with the sim closed).

- Series names come from `data/series.json` in the plugin folder: `{ "231": "Formula Vee", ... }`.
  iRacing only sends the series ID, not its name. An ID not in the file shows just `starts in <time>`.
- Logos come from `data/logos/<series id>.png` in the plugin folder.
- The start time is an estimate: time left in this session plus the length of each session before the race.
  It does not count the short gaps between sessions.

## Build

Uses the official [obs-plugintemplate](https://github.com/obsproject/obs-plugintemplate) build system.

- Every push builds the plugin and the installer (`build-aux/installer.iss`) on GitHub Actions.
- Pushing a version tag such as `1.0.1` also publishes a GitHub Release with the installer.
  Bump `version` in `buildspec.json` to match before tagging.
- Locally (Visual Studio 2022): `cmake --preset windows-x64` then `cmake --build --preset windows-x64`.

## Tests

```bash
g++ -std=c++17 -Isrc tests/test_logic.cpp src/rules.cpp src/iracing.cpp src/next-race.cpp -o test_logic && ./test_logic
```
