# Security policy

## Supported versions

Security fixes go into the latest release. DrumTuna is young, so one version is supported at a time.

## Report a vulnerability

Please don't open a public issue. Use [GitHub's private reporting form](https://github.com/andrmagg2001/DrumTuna/security/advisories/new), which only the maintainer can read. Include what you found, how to reproduce it, the DrumTuna version, the plugin format and the host.

You'll get an answer within a week. Once a fix is released, the advisory is published with credit to you, unless you'd rather stay anonymous.

## Scope

DrumTuna runs inside your DAW's process, so a crash or a memory error in the plugin takes the whole session with it. In scope:

- the plugin and the Standalone app: audio processing, the analysis thread, and the state restored from a saved project;
- the interface: a web page served from inside the plugin binary, which may only load its own files and carries a Content Security Policy;
- the installer, and the `analyze_wav` tool, which parses WAV files.

DrumTuna makes no network connections. Bugs in JUCE, the VST3 SDK or the AudioUnitSDK belong upstream too, but tell us as well if DrumTuna is affected.
