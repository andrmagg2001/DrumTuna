# Third-party software

DrumTuna is licensed under the [GNU AGPL v3 or later](LICENSE). Everything below keeps its own licence. The installer shows the licence followed by the notices of every library compiled into the plugin (built by `packaging/build_pkg.sh`).

## In the product

| Name | Version or commit | Licence | Use | Path |
|---|---|---|---|---|
| pocketfft (C++, header-only) | commit `2b80f5e8f323e5c5f5aa8f4f579265d9c364728d`, branch `cpp` | BSD-3-Clause | the engine's FFT | `engine/third_party/pocketfft/` |
| JUCE | 9.0.4 (archive, SHA-256 `e2bee25d5c776118aea550ad168a3dc9520c0669a79bd9f5a72b9f404ee1c40a`) | AGPLv3 or the commercial JUCE licence; used under the AGPLv3 | plugin framework, Standalone app and editor | downloaded by CMake into `.cache/deps/juce-src/` (not in git) |
| VST3 SDK (inside JUCE) | the one in JUCE 9.0.4 | MIT | VST3 format | `.cache/deps/juce-src/modules/juce_audio_processors_headless/format_types/VST3_SDK/` |
| AudioUnitSDK (inside JUCE) | the one in JUCE 9.0.4 | Apache-2.0 | Audio Unit format | `.cache/deps/juce-src/modules/juce_audio_plugin_client/AU/AudioUnitSDK/` |
| Libraries vendored in JUCE's modules | listed in JUCE's [`JUCE.spdx.json`](https://github.com/juce-framework/JUCE/blob/9.0.4/JUCE.spdx.json) | zlib, HarfBuzz and LunaSVG (MIT), SheenBidi (Apache-2.0), libpng, IJG JPEG, libwebp, FLAC, Ogg, Vorbis and Opus (BSD-3-Clause) | images, fonts, compressed resources and audio formats inside JUCE | `.cache/deps/juce-src/modules/` |
| AAX SDK (inside JUCE) | the one in JUCE 9.0.4 | Avid licence or GPLv3 | AAX format, only with `DRUMTUNA_BUILD_AAX=ON`; not in the installer | `.cache/deps/juce-src/modules/juce_audio_plugin_client/AAX/SDK/` |
| @juce-framework/webview | 1.0.0 | AGPL-3.0-only or the JUCE licence | JavaScript bridge between page and plugin, in the interface bundle | `ui/node_modules/@juce-framework/webview/` |
| Archivo (variable font) | latin and latin-ext subsets | OFL-1.1 | the interface's typeface, inside the plugin | `ui/src/fonts/` (licence in `OFL.txt`) |

## Development only

| Name | Version or commit | Licence | Use | Path |
|---|---|---|---|---|
| doctest | 2.5.3 | MIT | unit tests | `engine/tests/third_party/doctest/` |
| dr_wav (dr_libs) | commit `dfbebc36e7a17a0f9511798c1bd77d96f0e74413` (v0.14.7) | public domain or MIT-0 | reading WAV files in `analyze_wav` | `tools/third_party/dr_libs/` |
| Vite | 8.3.5 | MIT | builds the interface | `ui/node_modules/` |
| TypeScript | 7.0.2 | Apache-2.0 | type checks the interface | `ui/node_modules/` |

## External tools (not in the product, not in the repository)

| Name | Version | Licence | Use |
|---|---|---|---|
| pluginval | 1.0.4 | GPL-3.0 | validates the VST3 and the AU, locally (`.cache/tools/pluginval.app`) and in CI |
| playwright-core | 1.65.2 | Apache-2.0 | screenshots of the interface and the README animation (`.cache/tools/shots/`) |
| FFmpeg | 7.1.1 | LGPL-2.1 or GPL | turns the screen recording into `docs/images/tuner.gif` |
| GitHub Actions: `actions/checkout`, `setup-node`, `upload-artifact`, `configure-pages`, `upload-pages-artifact`, `deploy-pages` | as pinned in `.github/workflows/` | MIT | CI, the live demo and releases |
