## What and why

<!-- What changes, and the problem it solves. Link the issue: "Fixes #12". -->

## How it was tested

- [ ] `ctest --preset dev` (engine)
- [ ] `ctest --preset plugin-dev` and pluginval at strictness 10, if the plugin changed
- [ ] The interface in the browser demo and inside the plugin, if the interface changed
- [ ] `synth_report` before and after, if the pitch analysis changed (table below)

## Checklist

- [ ] Nothing new on the audio thread: no allocation, locks, I/O or logging
- [ ] New dependencies are permissively licensed and listed in `THIRD_PARTY.md`
- [ ] `CHANGELOG.md` updated, for user-visible changes
- [ ] Docs updated
