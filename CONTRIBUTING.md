# Contributing to DrumTuna

Thanks for helping. DrumTuna gets better in three ways, and the first two need no code at all.

1. **Recordings of real drums.** The engine is proven on synthetic strikes. Real kits, rooms and mics are where it still has to earn trust, so a short recording of your drum, with what DrumTuna read and what you expected, is the most useful thing you can send. See [Send a recording](#send-a-recording).
2. **Reports from your DAW.** If DrumTuna misbehaves in a host, open a [bug report](https://github.com/andrmagg2001/DrumTuna/issues/new?template=bug_report.yml). If it works, say so in [Discussions](https://github.com/andrmagg2001/DrumTuna/discussions) with your host and its version: it fills in the [host test matrix](docs/host-test-matrix.md).
3. **Code.** Fixes, tests, ports and features. For anything bigger than a fix, open an issue or a discussion first, so we agree on the approach before you spend an evening on it.

Everyone taking part follows the [Code of Conduct](CODE_OF_CONDUCT.md). Security problems go through the [security policy](SECURITY.md), never through public issues.

## Send a recording

Follow [docs/recording-protocol.md](docs/recording-protocol.md), zip the WAV and attach it to a [Wrong reading](https://github.com/andrmagg2001/DrumTuna/issues/new?template=wrong_reading.yml) issue. In short:

- a 48 kHz, 24-bit WAV, with no processing, peaks around −12 dBFS and never clipped;
- a close mic, with the other head muted;
- 5 to 10 strikes in the centre, at the same force, about 0.7 s apart;
- what DrumTuna showed, and an independent reference: a phone tuner, or the spectrum peak in [Sonic Visualiser](https://www.sonicvisualiser.org/).

By attaching a recording you agree that it may be used to test DrumTuna and kept in this repository as a test clip, under the project's licence.

## Build and test

Requirements and every option are in the [README](README.md#build-from-source). The short version:

```sh
# Engine, tests and tools: no JUCE, no Node
cmake --preset dev && cmake --build --preset dev && ctest --preset dev

# Everything, plugin included (downloads JUCE once, needs Node.js 22.12 or later)
cmake --preset plugin-dev && cmake --build --preset plugin-dev && ctest --preset plugin-dev

# Sanitizers
cmake --preset asan && cmake --build --preset asan && ctest --preset asan
cmake --preset tsan && cmake --build --preset tsan && ctest --preset tsan
```

The interface runs in a browser on a simulated backend: `cd ui && npm ci && npm run dev`, then open `http://localhost:5173/?demo=strike`.

Before a pull request that touches the plugin, run [pluginval](https://github.com/Tracktion/pluginval) at strictness 10 on the VST3 and the AU:

```sh
pluginval --strictness-level 10 --validate build/plugin-dev/plugin/DrumTuna_artefacts/Debug/VST3/DrumTuna.vst3
pluginval --strictness-level 10 --validate build/plugin-dev/plugin/DrumTuna_artefacts/Debug/AU/DrumTuna.component
```

On every pull request, CI builds and tests the engine (Release and ThreadSanitizer), the plugin (Release, and AddressSanitizer with UndefinedBehaviorSanitizer), runs pluginval and builds the interface.

## Rules of the code

**The audio thread.** `processBlock` copies samples into a lock-free queue and does nothing else: no allocation, no locks, no I/O, no logging, no blocking calls, no exceptions. All the analysis runs on the worker thread.

**The engine** (`engine/include/drumtuna/`):

- C++20, header-only, namespace `drumtuna`, no dependency on JUCE;
- parameters in seconds and hertz, never in samples, so they hold at every sample rate;
- deterministic: the same input always gives the same output;
- no allocation per strike after `prepare()`.

**Tests.** Every engine change comes with a test. `engine/tests/synth/Synth.h` generates strikes with a known pitch: membrane modes, stick noise, glide, room modes, other drums ringing along. If a change touches the pitch analysis, run `build/release/tools/synth_report` before and after, and paste the difference into the pull request.

**Warnings.** Our own targets build with strict warnings (`drumtuna_warnings`) and must build clean. Never attach them to third-party code.

**The interface** (`ui/`): plain TypeScript and CSS, no framework. The design system is in [DESIGN.md](DESIGN.md); use its tokens and type scale. The page loads nothing from the network, and the build adds a Content Security Policy that enforces it. Check every change in the browser demo and inside the plugin. The messages between page and plugin are in [docs/ui-contract.md](docs/ui-contract.md).

**Dependencies.** Only permissive licences go into the product: MIT, BSD, ISC, zlib, Apache-2.0, BSL-1.0, and OFL for fonts. No GPL or LGPL libraries, even though DrumTuna itself is AGPL. List every new dependency in [THIRD_PARTY.md](THIRD_PARTY.md) in the same pull request. The JavaScript bridge `@juce-framework/webview` must match the JUCE version.

**Style.** `.clang-format` and `.editorconfig` are in the repository. Code, comments and documentation are in English.

## Pull requests

- One topic per pull request, with a test wherever one fits.
- Commit messages follow [Conventional Commits](https://www.conventionalcommits.org/): `feat(engine): …`, `fix(plugin): …`, `docs: …`.
- A user-visible change gets a line in [CHANGELOG.md](CHANGELOG.md), in the section of the next version.
- CI must be green.

## Licence

DrumTuna is licensed under the [GNU Affero General Public License, version 3 or later](LICENSE). By contributing, you agree that your contribution is released under the same licence.

## Releasing

For maintainers.

1. Set the version in `CMakeLists.txt` (`project(DrumTuna VERSION …)`), `engine/include/drumtuna/Version.h` and `ui/package.json`, and give its section in `CHANGELOG.md` a date.
2. Commit, then tag and push the tag: `git tag -a v0.2.0 -m "DrumTuna 0.2.0"` and `git push origin v0.2.0`.
3. The **Release** workflow checks that the tag matches the version, builds and tests the plugin from the tagged code, builds the installer and opens a draft release with the package, its SHA-256 and the changelog. Review the draft and publish it. If the release already exists (made on the website), the installer is attached to it instead. To attach it again, run the workflow by hand with the tag: `gh workflow run release.yml -f tag=v0.2.0`.

The installer is signed and notarized when these repository secrets are set (Settings › Secrets and variables › Actions); without them it is built unsigned.

| Secret | Contents |
|---|---|
| `DEVELOPER_ID_APPLICATION_P12` | Developer ID Application certificate and key, `.p12`, base64 |
| `DEVELOPER_ID_INSTALLER_P12` | Developer ID Installer certificate and key, `.p12`, base64 |
| `DEVELOPER_ID_P12_PASSWORD` | Password of both `.p12` files |
| `DEVELOPER_ID_APPLICATION` | Identity name, e.g. `Developer ID Application: Name (TEAMID)` |
| `DEVELOPER_ID_INSTALLER` | Identity name, e.g. `Developer ID Installer: Name (TEAMID)` |
| `NOTARY_API_KEY` | App Store Connect API key, `.p8`, base64 |
| `NOTARY_API_KEY_ID` | Its key ID |
| `NOTARY_API_ISSUER` | Its issuer ID |
