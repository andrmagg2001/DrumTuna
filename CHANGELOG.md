# Changelog

All notable changes to DrumTuna are listed here. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and versions follow [Semantic Versioning](https://semver.org/).

## [0.1.0] - Unreleased

The first complete version: engine, plugin, interface and installer.

### Added

- **Analysis engine**, a header-only C++20 library with no JUCE dependency:
  - strike detection against an adaptive noise floor, with a rise criterion and a warm-up so the first buffer is never a strike;
  - decimation to about 8 kHz, a Hann window after the attack, an FFT zero-padded eight times, and parabolic peak interpolation on decibels;
  - the fundamental chosen by how well the peaks above it fit the modes of a circular membrane;
  - pitch glide correction: the strongest mode is tracked over short frames and fitted with an exponential, and the settled pitch is reported;
  - robust averaging in cents (median and median absolute deviation);
  - lug sessions that compare the dominant mode near each lug with the mean of the head;
  - presets for kick, snare, rack tom and floor tom;
  - a planner for tom targets: fourths, major and minor thirds, major and minor chords, fifths, from any reference tom, on notes or exact.
- **Plugin** in VST3, AU and Standalone for macOS 12 and later, as a universal binary for Apple silicon and Intel:
  - bit-exact pass-through with zero latency; mono, stereo, and mono to stereo;
  - analysis on its own thread, fed by a lock-free queue from the audio thread;
  - settings and the measured kit saved with the DAW project;
  - an input-only Standalone app.
- **Interface** in HTML, CSS and TypeScript inside a `juce::WebBrowserComponent`:
  - Strike mode: the note, the cents, a verdict, every strike on a cents ruler and a needle on the average;
  - Lugs mode: a ring of lugs with Tighten and Loosen, and the spread of the head;
  - a kit map with seven drums and their targets;
  - settings for the drum, averaging, lugs, threshold, input channel, reference A4 and note names;
  - clipped strikes shown and never counted, a "No input" status, keyboard and screen reader support;
  - a demo mode with simulated strikes for working in a browser, published as a [live demo](https://andrmagg2001.github.io/DrumTuna/) that also fits a phone.
- **Tools:** `analyze_wav` runs the engine on a WAV file; `synth_report` measures accuracy on synthetic strikes ([report](docs/reports/engine-accuracy.md)).
- **Tests:** engine unit tests on synthetic drums, plugin tests that drive the processor like a host, and an editor check in the real WebKit view. pluginval at strictness 10 and auval pass; the tests also run clean under AddressSanitizer, UndefinedBehaviorSanitizer and ThreadSanitizer (`asan` and `tsan` presets).
- **Security:** the built page carries a Content Security Policy and the editor only navigates to its own files.
- **Installer:** `packaging/build_pkg.sh` builds a `.pkg` with optional Developer ID signing and notarization. It shows the licence and the notices of every third-party library inside the plugin.
- **AAX:** builds with `-DDRUMTUNA_BUILD_AAX=ON`, unsigned and not in the installer.
- **Licence:** DrumTuna is free software under the GNU AGPL v3 or later.
- **Project:** continuous integration on GitHub Actions (engine, plugin, sanitizers, pluginval, interface); a release workflow that builds the installer for every version tag, signed and notarized when the Developer ID secrets are set; a contributor guide, code of conduct, security policy, citation file and issue forms.

### Known limitations

- Validated on synthetic strikes; validation on real recordings is in progress.
- Hands-on checks in each DAW are still to do ([matrix](docs/host-test-matrix.md)).
- The installer is not signed or notarized yet.
- Two coupled heads near the same pitch read between their peaks. A room mode or a sympathetic resonance within 6 to 8 dB of the drum can take over the reading.
