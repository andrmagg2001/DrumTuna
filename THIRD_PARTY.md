# Third-party

| Nome | Versione o commit | Licenza | Uso | Percorso |
|---|---|---|---|---|
| pocketfft (C++ header-only) | commit `2b80f5e8f323e5c5f5aa8f4f579265d9c364728d`, branch `cpp` | BSD-3-Clause | FFT del motore | `engine/third_party/pocketfft/` |
| doctest | 2.5.3 | MIT | unit test (solo sviluppo) | `engine/tests/third_party/doctest/` |
| dr_wav (dr_libs) | commit `dfbebc36e7a17a0f9511798c1bd77d96f0e74413` (v0.14.7) | public domain o MIT-0 | lettura WAV in `analyze_wav` (solo sviluppo) | `tools/third_party/dr_libs/` |
| JUCE | 9.0.4 (tarball, SHA256 `e2bee25d5c776118aea550ad168a3dc9520c0669a79bd9f5a72b9f404ee1c40a`) | AGPLv3 o licenza commerciale JUCE | framework di plugin, Standalone ed editor | scaricato da CMake in `.cache/deps/juce-src/` (fuori da git) |
| VST3 SDK (incluso in JUCE) | quello di JUCE 9.0.4 | MIT | formato VST3 | `.cache/deps/juce-src/modules/juce_audio_processors_headless/format_types/VST3_SDK/` |
| AudioUnitSDK (incluso in JUCE) | quello di JUCE 9.0.4 | Apache-2.0 | formato AU | `.cache/deps/juce-src/modules/juce_audio_plugin_client/AU/AudioUnitSDK/` |
| AAX SDK (incluso in JUCE) | quello di JUCE 9.0.4 | licenza Avid o GPLv3 | formato AAX, solo con `DRUMTUNA_BUILD_AAX=ON`; non nel pacchetto | `.cache/deps/juce-src/modules/juce_audio_plugin_client/AAX/SDK/` |
| @juce-framework/webview | 1.0.0 | AGPL-3.0-only o licenza JUCE | ponte JavaScript tra pagina e plugin, nel bundle della UI | `ui/node_modules/@juce-framework/webview/` |
| Archivo (font variabile) | sottoinsiemi latin e latin-ext | OFL-1.1 | font della UI, incluso nel plugin | `ui/src/fonts/` (licenza in `OFL.txt`) |
| Vite | 8.3.5 | MIT | build della UI (solo sviluppo) | `ui/node_modules/` |
| TypeScript | 7.0.2 | Apache-2.0 | type check della UI (solo sviluppo) | `ui/node_modules/` |

## Strumenti esterni (non nel prodotto, non nel repo)

| Nome | Versione | Licenza | Uso |
|---|---|---|---|
| pluginval | 1.0.4 | GPL-3.0 | validazione di VST3 e AU (`.cache/tools/pluginval.app`) |
| playwright-core | 1.65.2 | Apache-2.0 | screenshot della UI e GIF del README (`.cache/tools/shots/`) |
| FFmpeg | 7.1.1 | LGPL-2.1 o GPL | conversione del video in `docs/images/tuner.gif` |
