<!-- © 2026 Danvion Michael Grant — all rights reserved -->

# Custom Arp: an arpeggiator plugin for FL Studio

Custom Arp is a VST3 instrument. Hold a chord and it plays the notes one at a time, synced to FL Studio's tempo. A built-in synth means it makes sound by itself. It also sends its notes out as MIDI, so it can play any other FL Studio instrument.

![Custom Arp window](dmgrant-custom-arp-screenshot.png)

## Controls

| Control | What it does |
| --- | --- |
| Rate | Step length: 1/4, 1/8, 1/16, 1/32, and triplets (1/4 T, 1/8 T, 1/16 T) |
| Pattern | Up, Down, Up-Down, Random, As Played, Converge (lowest, highest, second-lowest...) |
| Latch | Keeps playing after you let go. A new chord replaces the old one |
| Octaves | How many octaves the pattern covers (1 to 4) |
| Gate | How long each note lasts, as a share of a step |
| Swing | Pushes every second step late, for a shuffle feel |
| Velocity | Base note velocity (1 to 127) |
| Accent Every / Accent Amt | Adds velocity to every Nth step (0 turns it off) |
| Probability | Chance that each step plays. Below 100% you get random gaps |
| Synth On, Wave, Cutoff, Release, Volume | The built-in synth. Turn Synth On off to use only the MIDI output |

When FL Studio's transport is playing, the arp locks to the song position, so patterns line up with the bar. When it's stopped, the arp keeps running at the project tempo, so you can play it live.

---

## 1. Build the plugin

You need to compile this project once to get a `.vst3` file. Choose **one** of the options below.

### Option A: let GitHub build it (no software to install)

1. Create a free GitHub account and a new, empty repository.
2. Upload this folder's contents to the repository, keeping the `.github` folder.
3. Open the repository's **Actions** tab. The **Build plugin** run starts by itself and takes about 10 minutes.
4. When it finishes, open the run and download **dmgrant-custom-arp-Windows** (or **-macOS**) from the **Artifacts** section.
5. Unzip it. `VST3/Custom Arp.vst3` is your plugin.

### Option B: build it on Windows

1. Install [Visual Studio 2022 Community](https://visualstudio.microsoft.com/) with the **Desktop development with C++** workload. It includes CMake.
2. Install [Git](https://git-scm.com/).
3. Open **Developer PowerShell for VS 2022** in this folder and run:

```powershell
cmake -B build
cmake --build build --config Release --target CustomArp_VST3
```

The first build downloads JUCE (the audio framework) and takes 5 to 10 minutes. The plugin appears at `build\CustomArp_artefacts\Release\VST3\Custom Arp.vst3`.

### Option C: build it on macOS

1. Install Xcode from the App Store, then run `xcode-select --install` in Terminal.
2. Install CMake (`brew install cmake`, or from cmake.org).
3. In this folder, run:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --target CustomArp_VST3 CustomArp_AU --parallel
```

The plugin appears in `build/CustomArp_artefacts/Release/VST3/` (plus an AU in `AU/`).

---

## 2. Install it

Copy `Custom Arp.vst3` (the whole folder) to the standard VST3 location:

- **Windows:** `C:\Program Files\Common Files\VST3\`
- **macOS:** `~/Library/Audio/Plug-Ins/VST3/` (for the AU version: `~/Library/Audio/Plug-Ins/Components/`)

On macOS, a plugin you built yourself works without changes. A plugin downloaded from GitHub may be blocked by macOS security. If so, run `xattr -cr ~/Library/Audio/Plug-Ins/VST3/Custom\ Arp.vst3` in Terminal.

## 3. Load it in FL Studio

1. Open **Options → Manage plugins**, then click **Find installed plugins** (Start scan).
2. Find **Custom Arp** in the list and click the star next to it so it appears in your plugin browser.
3. Add it to the Channel Rack: **+ (Add) → Custom Arp**.
4. Select the channel, hold a chord on your MIDI keyboard (or draw a chord in the Piano Roll), and press play.

**Tip:** FL Studio's own channel arpeggiator lives in **Channel settings → Misc functions → Arpeggiator**. Keep it **off** for this channel, or the two arpeggiators will fight each other.

## 4. Use it to play other FL Studio instruments (optional)

The arp's notes can drive another instrument, such as FLEX, Sytrus or a third-party synth:

1. In Custom Arp's plugin window, click the **gear icon** (Plugin wrapper settings) at the top left.
2. Find the **MIDI** section and set **Output port** to a free number, for example `1`.
3. Open the target instrument's wrapper settings and set its **Input port** to the same number.
4. Turn off **Synth On** in Custom Arp if you only want to hear the other instrument.

Wrapper menus have moved between FL Studio versions. If you can't find these options, check FL Studio's online manual for "MIDI Out" and "Plugin Wrapper."

---

## Project files

| File | Purpose |
| --- | --- |
| `Source/ArpEngine.h` | Note buffer and pattern generator (plain C++, easy to extend) |
| `Source/PluginProcessor.*` | Sample-accurate clock, host sync, swing, accents, MIDI out |
| `Source/SynthVoice.h` | Built-in synth voice (PolyBLEP oscillator, low-pass filter, envelope) |
| `Source/PluginEditor.*` | The plugin window |
| `Tests/ArpEngineTest.cpp` | Checks every pattern and latch behaviour |
| `Tests/HostTest.cpp` | Runs the plugin in a simulated host to check timing, gate and swing |
| `.github/workflows/build.yml` | Automatic Windows and macOS builds |

### Adding your own pattern

1. Add a name to the `Pattern` enum in `ArpEngine.h`.
2. Add a `case` for it in `buildSequence()` that reorders `out`.
3. Add the same name to the `pattern` choice list in `PluginProcessor.cpp`, in the same position.

### Run the tests

```bash
cmake -B build -DARP_BUILD_HOST_TEST=ON
cmake --build build --target ArpEngineTest ArpHostTest
./build/ArpEngineTest
./build/ArpHostTest_artefacts/Release/ArpHostTest
```

## Licensing note

This project uses [JUCE](https://juce.com), downloaded automatically during the build. JUCE 8 is available under the AGPLv3 open-source license or a commercial license, which has a free tier for small developers. Check [juce.com/get-juce](https://juce.com/get-juce) before you sell or distribute the plugin. VST is a trademark of Steinberg Media Technologies GmbH.

---

© 2026 Danvion Michael Grant — all rights reserved
