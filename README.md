<div align="center">

<img src="packaging/icon/icon-1024.png" alt="DrumTuna app icon" width="112">

# DrumTuna

**A tuner that understands drums.**

Strike a tom and read its note, to the cent. Go round the lugs and even out the head.<br>
Plan the intervals across your whole kit. Free and open source: VST3, AU and Standalone for macOS.

[![CI](https://github.com/andrmagg2001/DrumTuna/actions/workflows/ci.yml/badge.svg)](https://github.com/andrmagg2001/DrumTuna/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/andrmagg2001/DrumTuna?include_prereleases&sort=semver&label=release)](https://github.com/andrmagg2001/DrumTuna/releases)
[![License: AGPL v3](https://img.shields.io/badge/license-AGPL--3.0-86a0ff)](LICENSE)
[![Live demo](https://img.shields.io/badge/live%20demo-try%20it%20in%20your%20browser-e6dbbf)](https://andrmagg2001.github.io/DrumTuna/)

[![macOS 12+](https://img.shields.io/badge/macOS-12%2B-000000?logo=apple&logoColor=white)](#requirements)
[![Universal binary](https://img.shields.io/badge/Apple%20silicon%20%2B%20Intel-universal-4a4a4a)](#requirements)
[![Formats](https://img.shields.io/badge/formats-VST3%20%7C%20AU%20%7C%20Standalone-e5482f)](#works-in-your-daw)
[![Latency](https://img.shields.io/badge/latency-0%20samples-86a0ff)](#works-in-your-daw)
[![pluginval](https://img.shields.io/badge/pluginval-strictness%2010%20passed-2ea44f)](#quality-checks)
[![auval](https://img.shields.io/badge/auval-passed-2ea44f)](#quality-checks)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?logo=cplusplus&logoColor=white)](#build-from-source)
[![JUCE](https://img.shields.io/badge/JUCE-9.0.4-8DC63F)](https://juce.com)

[Live demo](https://andrmagg2001.github.io/DrumTuna/) · [Install](#install) · [Use it](#use-it) · [How it works](#how-it-works) · [Accuracy](#accuracy) · [Build](#build-from-source) · [Contribute](#contribute) · [FAQ](#faq)

<br>

<img src="docs/images/tuner.gif" alt="DrumTuna in Strike mode reading a rack tom as D3, 4 cents sharp, averaged over four strikes, next to a map of the whole kit with tom targets" width="880">

<sub>Captured from DrumTuna's built-in demo mode, which plays simulated strikes. <a href="https://andrmagg2001.github.io/DrumTuna/"><b>Try it in your browser</b></a>.</sub>

</div>

---

## Why not just use a guitar tuner?

Because a drum is not a string. Point a chromatic tuner at a tom and the needle jumps all over the place, for good reasons:

| A guitar tuner expects | A drum gives it |
|---|---|
| A steady note that lasts | A strike that dies away in a few hundred milliseconds |
| A clean start | Stick noise in the first milliseconds |
| Harmonics at 1 : 2 : 3 : 4 | Membrane modes at 1 : 1.59 : 2.14 : 2.30 : 2.65 : 2.92 |
| One pitch | A pitch that starts sharp and falls as the head settles |

DrumTuna is built for exactly this signal. It waits for the strike, skips the attack, listens to the ringing head, recognises the pattern of a vibrating membrane, corrects the pitch glide and averages your strikes until the number stops moving.

## What it does

<table>
<tr>
<td width="50%" valign="top"><img src="docs/images/strike.png" alt="Strike mode: the note D3 in very large type, plus 5 cents, Sharp, 147.3 Hz, four strike dots on a cents ruler, and the kit map with the snare, kick and floor tom measured"></td>
<td width="50%" valign="top"><img src="docs/images/lugs.png" alt="Lugs mode: lug 3 is 11 cents below the mean with Tighten, and a ring of six lugs shows a 15 cent spread, with arrows on lugs 3, 4 and 6"></td>
</tr>
<tr>
<td valign="top"><b>Strike.</b> Hit the drum. The note fills half the screen, with the cents, a word (Sharp, Flat, In tune) and the frequency. Every strike lands as a dot on the ruler at its exact value, and a needle follows the average.</td>
<td valign="top"><b>Lugs.</b> Strike near each tension rod, round the head. The ring shows every lug against the mean of the head, with an arrow and Tighten or Loosen on every lug that is off by more than 3 cents.</td>
</tr>
</table>

- **Reads the note, not an overtone.** Strike detection, a window that starts after the attack, a long zero-padded FFT and the mode pattern of a circular membrane. Under a cent of error on synthetic strikes, even with noise at 10 dB SNR ([numbers](#accuracy)).
- **Numbers that stand still.** Averages 1 to 16 strikes, throws out the odd bad one, and tells you how consistent your strikes were ("spread 0.9 cents").
- **Lug by lug.** 3 to 16 lugs, 1 to 8 strikes per lug. It moves to the next lug on its own; click any lug to measure it again after a turn of the key.
- **Your whole kit on one map.** Kick, snare, three rack toms and two floor toms, seen from the throne. Pick an interval scheme (fourths, major or minor thirds, major or minor chord, fifths) and a reference tom: every other tom gets a target note and an arrow showing which way to go.
- **Presets for every drum.** Kick, snare, rack tom and floor tom each set the pitch range and the analysis window for that drum.
- **Knows a bad strike.** A clipped strike is shown dimmed, labelled, and never counted. The status tells you when there is no input.
- **Never touches your sound.** Bit-exact pass-through, zero latency, analysis on its own thread.
- **Readable from the drum stool.** A huge note, high contrast, a window that resizes from 640 × 420 to 1920 × 1200. Reference A4 from 415 to 466 Hz, note names in C D E or Do Re Mi.

## Install

1. Download `DrumTuna-0.1.0.pkg` from [Releases](https://github.com/andrmagg2001/DrumTuna/releases), or [build it yourself](#build-from-source). The release notes give its SHA-256 if you want to check the download.
2. Open it and follow the installer. **Customize** lets you leave out any of the three parts:

   | Part | Installed to |
   |---|---|
   | VST3 plugin | `/Library/Audio/Plug-Ins/VST3/DrumTuna.vst3` |
   | Audio Unit | `/Library/Audio/Plug-Ins/Components/DrumTuna.component` |
   | Standalone app | `/Applications/DrumTuna.app` |

3. Rescan plugins in your DAW if it doesn't find DrumTuna on its own.

> [!NOTE]
> Until the release builds are signed and notarized, macOS blocks the installer the first time you open it. Open **System Settings › Privacy & Security**, scroll down and click **Open Anyway**.

<details>
<summary>Uninstall</summary>

```sh
sudo rm -rf /Library/Audio/Plug-Ins/VST3/DrumTuna.vst3 \
            /Library/Audio/Plug-Ins/Components/DrumTuna.component \
            /Applications/DrumTuna.app
sudo pkgutil --forget com.drumtuna.drumtuna.vst3
sudo pkgutil --forget com.drumtuna.drumtuna.au
sudo pkgutil --forget com.drumtuna.drumtuna.app
```

</details>

## Use it

### Hook up a mic

- **In a DAW:** put DrumTuna on the drum's track, as an insert effect. A plugin only hears live input when the track monitors its input: the **I** button in Logic, Monitor set to **In** (or the track armed) in Live, the track armed with record monitoring on in Reaper.
- **Without a DAW:** open the DrumTuna app, pick your audio interface and input under **Options › Audio/MIDI Settings**, and allow microphone access when macOS asks.
- **Placement:** a close mic, a few centimetres above the batter head and in from the rim. The closer the mic, the less the room gets in.
- **Gain:** hit as hard as you will tune and keep the input meter out of the red. Clipped strikes are not counted.

> [!TIP]
> DrumTuna reads playback too. Drop it on a recorded tom track and play it back to find out what a drummer tuned to.

### Tune a drum (Strike)

1. Pick the drum on the kit map. The preset (kick, snare, rack tom, floor tom) follows.
2. Strike in the middle of the head, at the same force each time.
3. Read the note and the cents. The average fills up over 4 strikes (1 to 16, in settings); **New average** starts over after you turn a key.

### Even out the head (Lugs)

1. Switch to **Lugs** and set the number of lugs (6 lugs, 2 strikes each by default).
2. Strike about 3 to 4 cm in from lug 1, at twelve o'clock, then go clockwise. DrumTuna moves on to the next lug after the set number of strikes.
3. Follow the arrows: **Tighten** on the lugs below the mean, **Loosen** on the lugs above it. Click a lug to measure it again.
4. The centre of the ring reads the spread across the head. Under 3 cents from the mean, every lug is even.

### Plan the kit

1. Click a drum on the map to arm it, then strike it in Strike mode: its reading goes into that slot.
2. Choose an interval scheme and the reference tom (**Fourths**, **from Tom 1**).
3. Every other tom you have measured shows its target in blue, with an arrow and the cents to go. **Targets on notes** snaps targets to the nearest equal-tempered note; turn it off for exact intervals from the reference.

### Settings

| Setting | Range | Default | What it does |
|---|---|---|---|
| Drum | Kick, Snare, Rack tom, Floor tom | Rack tom | Pitch range and analysis window |
| Strikes averaged | 1 to 16 | 4 | Strikes in the Strike mode average |
| Lugs on this head | 3 to 16 | 6 | Lugs in the ring |
| Strikes per lug | 1 to 8 | 2 | Strikes before moving to the next lug |
| Strike threshold | 6 to 36 dB | 18 dB | How far above the background noise a strike must rise |
| Input | Left + Right, Left, Right | Left + Right | Which channel to listen to on a stereo track |
| Reference A4 | 415 to 466 Hz | 440 Hz | Every note and target is measured from this pitch |
| Note names | C D E, Do Re Mi | C D E | How notes are written |

Everything is saved with your DAW project, including the measured kit. None of it is automatable, on purpose: a tuner has nothing to automate.

## Works in your DAW

| Format | Hosts |
|---|---|
| **VST3** | Ableton Live, Bitwig Studio, Cubase and Nuendo, Studio One, FL Studio, Reaper, and any other VST3 host |
| **Audio Unit** | Logic Pro, GarageBand, MainStage, Ableton Live, Reaper, Studio One, and any other AU host |
| **Standalone** | No DAW at all: straight from your audio interface |
| **AAX** (Pro Tools) | Builds from source with `-DDRUMTUNA_BUILD_AAX=ON`. Pro Tools only loads it once it is signed with PACE tools, which needs an Avid developer account, so it is not in the installer. |

- Mono, stereo, and mono in with stereo out.
- 44.1 to 192 kHz, any buffer size.
- Zero latency reported to the host. The audio passes through bit for bit.
- Light on the CPU: the analysis takes well under 1 % of one core per instance.

### Quality checks

- [pluginval](https://github.com/Tracktion/pluginval) 1.0.4 at **strictness 10** (its strictest level) passes on the VST3 and the AU, in Debug and Release.
- Apple's `auval` passes on the AU.
- Plugin tests drive the processor like a host would: every bus layout, bit-exact pass-through, analysis at 44.1 to 192 kHz, input selection, saving and restoring state.
- Engine and plugin tests also run clean under AddressSanitizer, UndefinedBehaviorSanitizer and ThreadSanitizer.
- An editor check opens the real interface in WebKit, plays strikes into it and checks what it shows.
- Every push and pull request runs on [GitHub Actions](https://github.com/andrmagg2001/DrumTuna/actions/workflows/ci.yml): the engine in Release and under ThreadSanitizer, the plugin in Release and under AddressSanitizer, pluginval on both formats (without its editor tests, which need a screen), and the interface build.
- Hands-on checks in each DAW are tracked in [docs/host-test-matrix.md](docs/host-test-matrix.md).

## How it works

```mermaid
flowchart LR
    A["Audio thread<br/>copies samples"] -->|"lock-free queue"| B["Decimate<br/>to about 8 kHz"]
    B --> C["Strike<br/>detection"]
    C --> D["Skip the<br/>attack"]
    D --> E["Hann window<br/>zero-padded FFT"]
    E --> F["Peaks with<br/>parabolic interpolation"]
    F --> G["Membrane<br/>mode match"]
    G --> H["Glide<br/>correction"]
    H --> I["Robust<br/>average"]
    I -->|"lock-free snapshot"| J["Interface"]
```

**Strike detection.** An envelope follower tracks the input against an adaptive estimate of the background noise. A strike has to clear that floor by the threshold (18 dB by default) and jump at least 9 dB within about 10 ms, so slow swells and the decay of the last strike never trigger one.

**A window after the attack.** The first 12 to 20 ms are mostly stick noise, so the analysis window starts after them and lasts 0.22 s (snare) to 0.45 s (kick). It is zero-padded eight times before the FFT, and every peak is refined by fitting a parabola to the decibel values around it. That puts a peak's frequency between the FFT bins, to a small fraction of a cent.

**Membrane physics, not harmonics.** An ideal circular membrane vibrates in modes set by the zeros of Bessel functions: (0,1) is the fundamental, then (1,1) at 1.593 times its frequency, (2,1) at 2.136, (0,2) at 2.295, (3,1) at 2.653 and (1,2) at 2.917. Pitch methods built for strings and voices, like the harmonic product spectrum, look for 2× and 3×, which a drum doesn't have. DrumTuna scores every candidate peak by how well the peaks above it fit the membrane pattern, with ±8 % of slack for air loading. A loud overtone, a room mode or another drum ringing along can't take over the reading.

**The glide.** Straight after a hit the head is stretched a little further, so the pitch starts sharp and falls with a time constant of 50 to 150 ms. DrumTuna tracks the strongest mode over short frames, fits an exponential to its fall and reports the pitch the head settles at, which is the pitch you hear.

**Lug mode.** A strike near a lug excites the modes with nodal lines more than the fundamental. In Lugs mode DrumTuna follows the dominant mode in a wider band, so the comparison between lugs is like for like.

**Averaging.** Strikes are averaged in cents, with the median and the median absolute deviation to throw out the odd bad strike.

**Real-time safety.** The audio callback only copies samples into a lock-free single-producer, single-consumer queue: no allocation, no locks, no I/O. Decimation, FFT and analysis run on a worker thread, and the results reach the interface through a lock-free triple buffer. A strike takes under 5 ms to analyse, even at 192 kHz.

**The engine stands alone.** It is a header-only C++20 library in [`engine/include/drumtuna/`](engine/include/drumtuna/), with no dependency on JUCE. It works in seconds and hertz, never in samples, is deterministic, and allocates nothing per strike after `prepare()`. The FFT is [pocketfft](https://gitlab.mpcdf.mpg.de/mtr/pocketfft/-/tree/cpp).

**The interface is a web page.** HTML, CSS and TypeScript, built with Vite and served from inside the plugin binary to a `juce::WebBrowserComponent` (WebKit on macOS). Nothing loads from the network. Its design system, laid out like a tracking session with masking-tape labels, grease-pencil marks and ballpoint targets, is in [DESIGN.md](DESIGN.md).

## Accuracy

Measured on synthetic strikes with known pitch: Monte Carlo runs with fixed seeds, random pitch, mode amplitudes, decays and sample rate. Errors in cents; 1 cent at 100 Hz is 0.06 Hz.

| Scenario (200 runs each) | Error, 95th percentile |
|---|---|
| Rack tom, six modes and stick attack, white noise at 30 dB SNR | 0.03 cents |
| Same, white noise at 10 dB SNR | 0.31 cents |
| Same, pink noise at 20 dB SNR | 0.59 cents |
| Kick / snare, 30 dB SNR | 0.06 / 0.02 cents |
| Off-centre strike, (1,1) mode loudest | 0.04 cents |
| Pitch glide of 5 % (84 cents), settling in 50 to 150 ms | 0.44 cents |
| Kick with a room mode at 57 Hz, 12 dB below it | 1.52 cents |
| Floor tom with a sympathetic kick, 14 dB below it | 0.05 cents |
| Clipped input, +12 dB of drive | 0.44 cents, and all 200 flagged |

- **Detection:** 100 % of strikes in every scenario, and no false strike in 60 s of pink and white noise.
- **Averaging:** 5 strikes with 3 cents of scatter each average to 1.21 cents RMS, against 1.34 for a perfect estimator.
- **Known limits:** two coupled heads, both near the same pitch, read between their two peaks (95th percentile 8.9 cents): tune one head at a time with the other muted. A room mode or a sympathetic resonance almost as loud as the drum itself (6 to 8 dB below it) can win; a close mic keeps them far lower.

The full table, the signal models and how to rerun it are in [docs/reports/engine-accuracy.md](docs/reports/engine-accuracy.md). Validation on real recordings is in progress.

## Build from source

### Requirements

- macOS 12 or later, on Apple silicon or Intel
- Xcode or the Command Line Tools (C++20)
- CMake 3.22 or later, and Ninja
- Node.js 22.12 or later (or 20.19 or later), for the interface

```sh
brew install cmake ninja node
```

### Plugin and app

```sh
cmake --preset plugin-release      # downloads JUCE 9.0.4 once, into .cache/deps
cmake --build --preset plugin-release
ctest --preset plugin-release      # engine and plugin tests
packaging/build_pkg.sh             # installer: build/package/DrumTuna-0.1.0.pkg
```

The plugins land in `build/plugin-release/plugin/DrumTuna_artefacts/Release/`, and a copy goes to `~/Library/Audio/Plug-Ins` so your DAW finds them straight away.

To sign and notarize the installer for other people (Apple Developer Program needed):

```sh
cmake --preset plugin-release -DDRUMTUNA_HARDENED_RUNTIME=ON
cmake --build --preset plugin-release
packaging/build_pkg.sh --app-identity "Developer ID Application: Name (TEAMID)" \
                       --installer-identity "Developer ID Installer: Name (TEAMID)" \
                       --notary-profile <notarytool keychain profile>
```

### Engine only

No JUCE, no Node: the engine, its tests and the command line tools.

```sh
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

| Preset | Builds | Directory |
|---|---|---|
| `dev` | Engine, tests, tools (Debug) | `build/dev` |
| `release` | Engine, tests, tools (Release) | `build/release` |
| `plugin-dev` | Everything, plus the plugin (Debug) | `build/plugin-dev` |
| `plugin-release` | Everything, plus the plugin (Release, universal) | `build/plugin-release` |
| `asan` | Engine and plugin with AddressSanitizer and UndefinedBehaviorSanitizer | `build/asan` |
| `tsan` | Engine with ThreadSanitizer | `build/tsan` |

| Option | Default | Effect |
|---|---|---|
| `DRUMTUNA_BUILD_TESTS` | `ON` | Engine and plugin tests |
| `DRUMTUNA_BUILD_TOOLS` | `ON` | `analyze_wav` and `synth_report` |
| `DRUMTUNA_BUILD_PLUGIN` | `OFF` (`ON` in the plugin presets) | The JUCE plugin and app; downloads JUCE |
| `DRUMTUNA_BUILD_AAX` | `OFF` | Also builds AAX |
| `DRUMTUNA_INSTALL_AFTER_BUILD` | `ON` | Copies the plugins into `~/Library/Audio/Plug-Ins` |
| `DRUMTUNA_HARDENED_RUNTIME` | `OFF` | Hardened runtime, needed for notarization |
| `DRUMTUNA_UI_DEV_SERVER` | `OFF` | The plugin loads the interface from the Vite dev server |

## Develop

**The interface in a browser.** No plugin needed: the page runs on a simulated backend that plays strikes in the same format as the plugin.

```sh
cd ui && npm ci && npm run dev
```

Open `http://localhost:5173/` and pick a situation from the bar at the bottom, or go straight to `?demo=strike`, `?demo=lugs`, `?demo=first`, `?demo=clip` or `?demo=quiet` for a bare page. The same build is published as the [live demo](https://andrmagg2001.github.io/DrumTuna/) on every change to the interface.

**The interface inside the plugin, with live reload.** Configure with `-DDRUMTUNA_UI_DEV_SERVER=ON` and keep `npm run dev` running. The messages between page and plugin are documented in [docs/ui-contract.md](docs/ui-contract.md).

**Your own recordings.** `analyze_wav` runs the engine on a WAV file and prints every strike:

```sh
build/release/tools/analyze_wav take.wav --drum tom --mode strike
build/release/tools/analyze_wav lugs.wav --drum snare --mode lugs --lugs 10 --csv lugs.csv
```

**The accuracy report.** `build/release/tools/synth_report` reruns every scenario above and prints the table (about 25 s).

**The real editor.** `DrumTuna Editor Check.app` in `build/plugin-dev/plugin/DrumTunaEditorCheck_artefacts/Debug/` opens the editor in WebKit, plays strikes into it, checks the page and quits with PASS or FAIL.

<details>
<summary>Repository layout</summary>

```
.
├── .github/                CI, live demo, releases, issue forms
├── engine/
│   ├── include/drumtuna/   analysis engine, header-only C++20
│   ├── tests/              unit tests and the synthetic drum generator
│   └── third_party/        pocketfft
├── plugin/
│   ├── Source/             JUCE processor, analysis thread, editor
│   └── tests/              plugin tests and the editor check
├── ui/                     the interface: TypeScript, CSS, Vite
├── tools/                  analyze_wav, synth_report
├── packaging/              installer script, icon, entitlements
├── docs/                   accuracy report, interface contract, recording protocol
├── cmake/                  JUCE download
├── CONTRIBUTING.md         how to help, build, test and release
├── DESIGN.md               design system of the interface
├── LICENSE                 GNU AGPL v3
└── THIRD_PARTY.md          dependencies and their licences
```

</details>

## FAQ

<details>
<summary><b>Is it free?</b></summary>

Yes. DrumTuna is free and open source under the GNU AGPL v3 (or later): use it on every machine and in every session you like, read the code, change it. If you share a changed version, share its source too.
</details>

<details>
<summary><b>Does DrumTuna change my sound?</b></summary>

No. The audio passes through bit for bit with zero latency, and the plugin tests check it. Leave it on the track while you record if you like.
</details>

<details>
<summary><b>It says "No input".</b></summary>

The track isn't hearing the mic. Record-arm the track or turn input monitoring on, check that the right input is selected, and in the Standalone app check **Options › Audio/MIDI Settings**. If the meter moves but strikes don't register, lower the strike threshold in settings.
</details>

<details>
<summary><b>The kick reads a different note on every strike.</b></summary>

Usually the room. In a small room the lowest room modes sit right inside a kick's range, and a mic far from the head hears them almost as loud as the drum. Move the mic close to the batter head and take the pillow out while you tune.
</details>

<details>
<summary><b>Which head am I measuring, batter or resonant?</b></summary>

Both ring together and pull on each other. Tune one head at a time and mute the other with a hand or a towel; that is also what Lugs mode expects.
</details>

<details>
<summary><b>What notes should my toms be?</b></summary>

There is no single answer, which is why the kit map lets you choose. Fourths are a common starting point; thirds and chords sound more melodic. Tune the reference tom where its head sounds best, then let DrumTuna place the others.
</details>

<details>
<summary><b>Does it work with electronic drums or triggers?</b></summary>

Triggers have no pitch to read, so no. Drum samples do: DrumTuna reads the pitch of any recorded or sampled drum.
</details>

<details>
<summary><b>Pro Tools? Windows? Linux?</b></summary>

AAX builds from source, but Pro Tools needs it signed with PACE tools before it will load it. Windows is on the roadmap: the engine is portable C++20 and the interface is a web page, so a Windows VST3 mostly needs a WebView2 build and testing. Linux is not planned yet.
</details>

<details>
<summary><b>Why are clipped strikes ignored?</b></summary>

Clipping flattens the top of the waveform and adds frequencies the drum never made. DrumTuna still shows a clipped strike, dimmed and labelled, so you know it happened, but leaves it out of every average. Turn the input gain down until the warning stays off.
</details>

## Roadmap

- [x] Engine: strike detection, membrane-aware pitch, glide correction, robust averaging
- [x] Lug mode, kit map with interval targets, presets
- [x] VST3, AU and Standalone, universal binary, installer
- [ ] Validation on real recordings of a full kit ([you can help](#contribute))
- [ ] Hands-on checks in every major DAW
- [ ] Signed and notarized release
- [ ] Windows VST3
- [ ] AAX for Pro Tools
- [ ] MIDI or OSC output of the readings
- [ ] Help with the batter and resonant head relationship

## Contribute

The most useful help needs no code at all.

- **Record your drums.** DrumTuna is proven on synthetic strikes; real kits, rooms and mics are the next test. Record a few strikes with the [recording protocol](docs/recording-protocol.md) and attach them to a [Wrong reading](https://github.com/andrmagg2001/DrumTuna/issues/new?template=wrong_reading.yml) issue, above all when the reading is off.
- **Tell us about your DAW.** A [bug report](https://github.com/andrmagg2001/DrumTuna/issues/new?template=bug_report.yml) when something breaks, a line in [Discussions](https://github.com/andrmagg2001/DrumTuna/discussions) when it works.
- **Write code.** Windows, AAX, MIDI output and more are on the [roadmap](#roadmap). [CONTRIBUTING.md](CONTRIBUTING.md) covers the build, the tests and the rules of the audio thread.

Everyone taking part follows the [Code of Conduct](CODE_OF_CONDUCT.md). Security issues go through the [security policy](SECURITY.md).

## License

DrumTuna is free software: you can use, study, share and change it under the terms of the [GNU Affero General Public License, version 3 or later](LICENSE). It is built on [JUCE](https://juce.com), used under the AGPLv3. Every dependency and its licence is listed in [THIRD_PARTY.md](THIRD_PARTY.md), and the installer shows their notices.

## Credits

Built with [JUCE](https://juce.com) and [pocketfft](https://gitlab.mpcdf.mpg.de/mtr/pocketfft), tested with [doctest](https://github.com/doctest/doctest) and [pluginval](https://github.com/Tracktion/pluginval), recordings read with [dr_wav](https://github.com/mackron/dr_libs). Set in [Archivo](https://github.com/Omnibus-Type/Archivo) by Omnibus-Type.

<div align="center">
<br>

**If DrumTuna saved you a soundcheck, a ⭐ helps other drummers find it.**

</div>
