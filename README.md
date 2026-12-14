# Cratedig

Cratedig is a sample browser for the sound folders you already have, as a VST3 plugin and a standalone app. Add any folder, such as your Splice downloads, packs you bought, or your own bounces, and Cratedig lists every sound in it with its instrument, whether it is a loop or a one-shot, its key and its tempo. Filter on those, listen, and drag the sound into your project.

Cratedig reads all of this from the file and folder names, the same names that sample packs and Splice already use: `OS_4AM_90_Perc_Loop_Kingston_1.wav` is a percussion loop at 90 BPM, and `Cymatics - 808 Mob 808 1 - C.wav` is an 808 one-shot in C. It never moves, renames or changes your files.

## Install

Run `Cratedig-<version>-Setup.exe` on Windows 10 or 11 (64-bit). It asks whether to install for all users or just you:

- **All users** (needs admin) puts the VST3 in `C:\Program Files\Common Files\VST3`, where FL Studio already looks.
- **Just me** puts it in `%LOCALAPPDATA%\Programs\Common\VST3`. Add that folder to FL Studio's plugin search paths.

The standalone app is optional and gets a Start menu entry. Then, in FL Studio, open Options > Manage plugins and click Find installed plugins. Uninstall from Windows Settings > Apps; your folders and favorites in `%APPDATA%\Cratedig` stay.

## Use it

- **Folders**: click **+ Add folder** in the sidebar. Cratedig looks through it and its subfolders in the background and remembers it. Hover a folder and click **×** to forget it, or click its name to open it in Explorer. **Rescan** picks up sounds you added or deleted since.
- **Browse**: **All sounds**, **One-shots**, **Loops** and **Favorites**.
- **Filters**: click instrument chips to keep only those instruments. The number on each chip is how many sounds it would show. Click a piano key to keep one key, and **Major** or **Minor** to keep one mode. Drag both ends of the tempo slider to keep a BPM range. In a DAW, **Project 128** keeps sounds at the project's tempo.
- **Search** matches every word you type against the file name, the pack and the instrument.
- **Listen**: click a row to play it once. Up and down arrows step through the list and play each sound, space plays and stops, Escape stops. The volume slider is at the bottom right.
- **Use a sound**: drag a row, or the big waveform at the bottom, into FL Studio's playlist, channel rack or any sampler. Right-click a row to show it in Explorer or copy its path.
- **Sort**: click a column title. **Shuffle** puts the results in a random order.
- **Favorites**: click the star at the end of a row.
- **Fix a tag**: when a name gives the wrong instrument, type, key or tempo, right-click the row and pick the right one. A small dot marks the values you set. **Reset to detected** goes back to what the name says. Your edits survive rescans and are kept with your favorites.

Cratedig keeps its folder list, favorites, tag edits and index in `%APPDATA%\Cratedig` on Windows and `~/Library/Application Support/Cratedig` on macOS. Every open Cratedig window shares them.

In FL Studio, load Cratedig as a generator from the plugin database. It plays the preview through its mixer track.

## What it reads from names

| What | How |
| --- | --- |
| Instrument | Words like kick, snare, clap, hat, perc, 808, bass, vocal, guitar, piano, synth, fx, riser. The file name counts first, then the folders from the nearest up. "no kick" does not count as a kick. |
| Loop or one-shot | "loop", or "one shot" and "hits" in the file name or folders. Otherwise a tempo in the name makes it a loop. |
| Tempo | `126bpm`, `126 BPM`, `80bmp`, or a bare number from 60 to 200 such as `_90_`. A folder named `140` or `125bpm` counts too. |
| Key | `Dmin`, `F#m`, `Bb`, `C# minor`, `(110, Cm)`. A lone capital letter like `_A_` counts unless it follows a word like loop or kit, or the sound is an unpitched drum. |
| Pack | The first folder under the folder you added, skipping folders named Samples, Packs or Audio. |

To see how it reads a folder of yours:

```powershell
./build-ninja/CratedigTests_artefacts/Release/CratedigTests.exe --report "E:\Samples"   # counts per instrument
./build-ninja/CratedigTests_artefacts/Release/CratedigTests.exe --dump "E:\Samples"     # one line per sound
```

## Build

Needs Windows 10 or 11, Visual Studio 2022 with **Desktop development with C++**, and CMake 3.24 or newer. CMake fetches JUCE 9.0.2. From this folder:

```powershell
./scripts/build.ps1          # builds and runs the tests
./scripts/install-vst3.ps1   # copies the VST3 to the per-user VST3 folder; -SystemWide for all users
./scripts/make-installer.ps1 # builds, tests and packages dist/Cratedig-<version>-Setup.exe; -SkipBuild to reuse the build
```

The installer needs Inno Setup 6.6 or later, installed or in the workspace's `..\.tools\innosetup7`. The C++ runtime is linked in, so users need no VC++ redistributable.

The VST3 and the standalone app are in `build-ninja/Cratedig_artefacts/Release`.

`CratedigTests.exe --snapshot window.png [search]` draws the window with your library into a PNG. `CratedigTests.exe --icon assets/icon.png` redraws the app icon from the logo in `src/Theme.cpp`, and `CratedigTests.exe --installer-art installer` redraws the installer's icon and wizard art from it.
