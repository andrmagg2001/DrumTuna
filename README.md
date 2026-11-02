# DrumTuna

![Status: early development](https://img.shields.io/badge/status-early%20development-orange)
![Platform: macOS](https://img.shields.io/badge/platform-macOS-lightgrey)
![Formats: VST3, AU, Standalone](https://img.shields.io/badge/formats-VST3%20%7C%20AU%20%7C%20Standalone-blue)
![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C)
![CMake 3.22+](https://img.shields.io/badge/CMake-3.22%2B-064F8C)

**Drum tuner plugin for macOS:** a VST3/AU audio plugin and Standalone app that measures the pitch of tom, snare and kick drum heads, lug by lug.

> **Status: early development.** The repository currently holds only the build skeleton and a smoke test. The analysis engine and the plugin don't exist yet: the features below are planned, not implemented.

## The problem

A guitar tuner works poorly on drums. It looks for a steady note with in-tune harmonics, and a strike on a drum head is nothing like that:

- **It's short:** the sound decays within a few hundred milliseconds.
- **The attack is noisy:** the first milliseconds are mostly stick noise.
- **It isn't harmonic:** the modes of an ideal membrane sit at 1 : 1.59 : 2.14 : 2.30 : 2.65 : 2.92, not 1 : 2 : 3.
- **The pitch drops:** right after the strike the head is under higher tension, so the frequency falls as the sound dies away.

DrumTuna is designed for this kind of signal.

## Planned features

- **Strike reading:** detects the strike and computes the fundamental, with note and offset in cents.
- **Strike averaging:** combines consecutive strikes into a stable value.
- **Per-lug mode:** strike near each lug and see how far it is from the average, in Hz and cents, to even out the tension.
- **Presets:** toms, snare and kick, with indicative frequency ranges to be verified experimentally.
- **Tom target notes:** suggests notes that give musical intervals between toms.
- **Interface:** large display, needle indicator, lug ring.

The plugin goes on a drum's channel in a DAW and passes the audio through unchanged. The Standalone app reads directly from an audio interface input.

## How it will work

```
audio thread             copies samples, leaves the audio untouched
     │  lock-free ring buffer
     ▼
analysis thread          detects the strike → skips the attack → window
     │                   → zero-padded FFT → peaks → fundamental
     │  latest result, lock-free
     ▼
interface                note, cents, needle, lugs
```

Key design choices:

- **Analysis stays off the audio thread.** The audio thread only copies samples, so analysis can't cause audio dropouts.
- **The engine is independent of the plugin.** It's a header-only C++ library with no JUCE dependency, testable from the command line with synthetic signals.
- **No methods built for harmonic instruments.** Techniques like the Harmonic Product Spectrum assume harmonics that a membrane doesn't have. The engine uses a long zero-padded FFT with parabolic peak interpolation, on a window that starts after the attack.

The engine will be tested first on synthetic signals (multiple modes, noise, frequency glide), then on real recordings.

## Building

### Requirements

- macOS with Xcode or the Command Line Tools (C++20 compiler)
- [CMake](https://cmake.org) 3.22 or later
- [Ninja](https://ninja-build.org)

```
brew install cmake ninja
```

### Build and test

```
cmake --preset dev
cmake --build --preset dev
ctest --preset dev --output-on-failure
```

| Preset | Build type | Directory |
|---|---|---|
| `dev` | Debug | `build/dev` |
| `release` | Release | `build/release` |

### CMake options

| Option | Default | Effect |
|---|---|---|
| `DRUMTUNA_BUILD_TESTS` | `ON` | Builds the engine tests |
| `DRUMTUNA_BUILD_TOOLS` | `ON` | Reserved for command line tools, not present yet |
| `DRUMTUNA_BUILD_PLUGIN` | `OFF` | Reserved for the JUCE plugin, not present yet |

## Repository layout

```
.
├── CMakeLists.txt         project and options
├── CMakePresets.json      build and test presets
├── THIRD_PARTY.md         dependencies and their licenses
└── engine/
    ├── include/drumtuna/  analysis engine (header-only)
    └── tests/             engine tests
```

## License

No license has been chosen yet: all rights reserved for now. Third-party dependencies are listed in [THIRD_PARTY.md](THIRD_PARTY.md).
